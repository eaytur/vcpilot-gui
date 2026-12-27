<#
Builds vcpilot-gui from source. Everything it creates goes into the "build"
folder and the Conan cache in your user folder. It changes nothing else and
does not need administrator rights.

You need Visual Studio 2022 or newer with "Desktop development with C++",
Qt 6.8 or newer for MSVC, Python 3 and Git.

    powershell -ExecutionPolicy Bypass -File build.ps1

-QtDir   The Qt folder, if it is not found by itself: C:\Qt\6.11.2\msvc2022_64
-Test    Also builds and runs the unit tests.
#>
param(
    [string]$QtDir,
    [switch]$Test
)

$ErrorActionPreference = 'Stop'
$libraryVersion = '0.1.0'
$root = $PSScriptRoot
$build = Join-Path $root 'build'
$app = Join-Path $build 'vcpilot-gui'

function Step($text) { Write-Host "`n== $text" -ForegroundColor Cyan }

# Runs a program and stops the script when it fails.
function Run($program) {
    & $program @args
    if ($LASTEXITCODE -ne 0) { throw "$program failed with exit code $LASTEXITCODE." }
}

if (Get-Process vcpilot-gui -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$app*" }) {
    throw 'vcpilot-gui is running. Right click its icon next to the clock, choose Quit, and try again.'
}

Step 'Looking for Qt'
if (-not $QtDir) {
    $QtDir = Get-ChildItem 'C:\Qt\6.*\msvc*_64' -Directory -ErrorAction SilentlyContinue |
        Where-Object { [version]$_.Parent.Name -ge [version]'6.8' } |
        Sort-Object { [version]$_.Parent.Name } |
        Select-Object -Last 1 -ExpandProperty FullName
}
if (-not $QtDir -or -not (Test-Path "$QtDir\bin\qmake.exe")) {
    throw 'Qt was not found. Pass its folder, for example: -QtDir C:\Qt\6.11.2\msvc2022_64'
}
Write-Host $QtDir

Step 'Getting Conan and CMake'
$tools = Join-Path $build 'tools'
if (-not (Test-Path "$tools\Scripts\python.exe")) {
    $python = if (Get-Command py -ErrorAction SilentlyContinue) { 'py' } else { 'python' }
    Run $python -m venv $tools
}
Run "$tools\Scripts\python.exe" -m pip install --quiet --disable-pip-version-check 'conan>=2.20,<3' 'cmake>=4.2,<5'
$env:PATH = "$tools\Scripts;$env:PATH"
Run conan profile detect --exist-ok

Step "Building libvcpilot $libraryVersion"
$library = Join-Path $build "libvcpilot-$libraryVersion"
if (-not (Test-Path $library)) {
    Run git -c advice.detachedHead=false clone --quiet --depth 1 --branch "v$libraryVersion" https://github.com/eaytur/libvcpilot $library
}
$settings = '-s:a', 'compiler.cppstd=23', '-s:a', 'build_type=Release'
Run conan create $library @settings --build=missing
Run conan install $root @settings --output-folder "$build\conan"

Step 'Building vcpilot-gui'
$tests = if ($Test) { 'ON' } else { 'OFF' }
Run cmake -S $root -B "$build\cmake" `
    "-DCMAKE_TOOLCHAIN_FILE=$build\conan\conan_toolchain.cmake" `
    "-DCMAKE_PREFIX_PATH=$QtDir" `
    "-DVCPILOT_GUI_BUILD_TESTS=$tests"
Run cmake --build "$build\cmake" --config Release --parallel
if ($Test) {
    Step 'Running the tests'
    Run ctest --test-dir "$build\cmake" --build-config Release --output-on-failure
}

Step 'Collecting the files'
if (Test-Path $app) { Remove-Item $app -Recurse }  # nothing old may stay behind
Run cmake --install "$build\cmake" --config Release --prefix $app

Write-Host "`nDone. Start $app\bin\vcpilot-gui.exe" -ForegroundColor Green
