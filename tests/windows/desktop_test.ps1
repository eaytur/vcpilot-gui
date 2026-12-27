# Starts the built app with simulated monitors and checks its widget on the
# Windows desktop: that it is where it was left, also after a restart, stays
# visible with "Show desktop", and survives a restart of Windows Explorer.
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$program = "$root\build\vcpilot-gui\bin\vcpilot-gui.exe"
$screenshots = "$root\build\screenshots"
$config = Join-Path ([IO.Path]::GetTempPath()) 'vcpilot-gui-test'
New-Item -ItemType Directory -Force $screenshots, $config | Out-Null

Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class Native {
    public struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string type, string title);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr window);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out Rect rect);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr window, uint relation);
    [DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(System.Drawing.Point point);
    [DllImport("user32.dll")] public static extern IntPtr GetAncestor(IntPtr window, uint kind);
}
'@ -ReferencedAssemblies System.Drawing.Primitives, System.Runtime.InteropServices

$env:QT_FORCE_STDERR_LOGGING = '1'
$title = 'Desk test'
$widget = @{
    name = $title
    blocks = @(
        @{ type = 'slider'; setting = 'brightness'; monitor = 'all' },
        @{ type = 'inputs'; monitor = 'DEMO-27'; items = @(
            @{ name = 'PC'; icon = 'desktop'; value = 15 }, @{ name = 'PS5'; icon = 'gamepad'; value = 17 }) }
    )
    place = @{ screen = 'none'; right = $false; bottom = $true; x = 120; y = 90 }
}
@{ widgets = @($widget) } | ConvertTo-Json -Depth 8 | Set-Content "$config\settings.json" -Encoding utf8

function Screenshot($name) {
    $bounds = [Windows.Forms.Screen]::PrimaryScreen.Bounds
    $image = [Drawing.Bitmap]::new($bounds.Width, $bounds.Height)
    [Drawing.Graphics]::FromImage($image).CopyFromScreen($bounds.Location, [Drawing.Point]::Empty, $bounds.Size)
    $image.Save("$screenshots\$name.png")
}

# The app adds its own name to window titles.
function Find-Widget {
    foreach ($text in $title, "$title - vcpilot", "$title — vcpilot") {
        $window = [Native]::FindWindow([NullString]::Value, $text)
        if ($window -ne [IntPtr]::Zero) { return $window }
    }
    return [IntPtr]::Zero
}

function Check($what, $condition) {
    if (-not $condition) {
        Screenshot 'failed'
        Get-Content "$screenshots\app.log"
        if ($process.HasExited) { Write-Host ('Exit code 0x{0:X8}' -f $process.ExitCode) }
        Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 3 -ErrorAction SilentlyContinue |
            ForEach-Object Message | Out-Host
        Get-Process | Where-Object MainWindowTitle | Format-Table Name, MainWindowTitle | Out-Host
        throw "FAILED: $what"
    }
    Write-Host "ok: $what"
}

function Get-Place {
    $rect = [Native+Rect]::new()
    [Native]::GetWindowRect((Find-Widget), [ref]$rect) | Out-Null
    return "$($rect.Left),$($rect.Top) to $($rect.Right),$($rect.Bottom)"
}

# True when nothing covers the middle of the widget.
function Test-OnScreen {
    $window = Find-Widget
    if ($window -eq [IntPtr]::Zero -or -not [Native]::IsWindowVisible($window) -or [Native]::IsIconic($window)) { return $false }
    $rect = [Native+Rect]::new()
    [Native]::GetWindowRect($window, [ref]$rect) | Out-Null
    $middle = [Drawing.Point]::new(($rect.Left + $rect.Right) / 2, ($rect.Top + $rect.Bottom) / 2)
    return [Native]::GetAncestor([Native]::WindowFromPoint($middle), 2) -eq $window
}

function Start-App {
    $process = Start-Process $program '--demo', '--background', '--config', $config -PassThru -RedirectStandardError "$screenshots\app.log"
    Start-Sleep 5
    Check 'the app is running' (-not $process.HasExited)
    return $process
}

$process = Start-App
Screenshot '1-started'
Check 'the widget exists' ((Find-Widget) -ne [IntPtr]::Zero)
$place = Get-Place
Write-Host "The widget is at $place"
$desktop = [Native]::FindWindow('Progman', [NullString]::Value)
Write-Host "The desktop is $desktop, the widget's owner is $([Native]::GetWindow((Find-Widget), 4))"
Check 'the widget belongs to the desktop' ([Native]::GetWindow((Find-Widget), 4) -eq $desktop)

$shell = New-Object -ComObject Shell.Application
$shell.MinimizeAll()
Start-Sleep 2
$shell.ToggleDesktop()
Start-Sleep 2
Screenshot '2-show-desktop'
Check 'the widget stays visible with "Show desktop"' (Test-OnScreen)
$shell.ToggleDesktop()
Start-Sleep 1

Stop-Process $process
$process.WaitForExit()
$process = Start-App
Check 'the widget is in the same place after a restart' ((Get-Place) -eq $place)

Stop-Process -Name explorer -Force
Start-Sleep 8
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) {
    Start-Process explorer
    Start-Sleep 8
}
Screenshot '3-explorer-restarted'
Check 'the app survives a restart of Explorer' (-not $process.HasExited)
Check 'the widget is back after a restart of Explorer' ([Native]::IsWindowVisible((Find-Widget)))
Check 'the widget is still in the same place' ((Get-Place) -eq $place)

# Opening the app a second time shows the window of the first one.
Start-Process $program '--demo', '--config', $config -Wait
Start-Sleep 4
Screenshot '4-main-window'
Check 'the app is still running' (-not $process.HasExited)
Stop-Process $process
