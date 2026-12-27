# vcpilot-gui

Control your monitors from the Windows desktop. Put small widgets anywhere on
it: sliders for brightness, contrast and volume, buttons that switch the input
("PC", "PS5"), and presets that change all monitors at once.

It is a Qt 6 app and uses [libvcpilot](https://github.com/eaytur/libvcpilot) to
talk to the monitors.

## Build it

There is no installer. You need Windows 11, Visual Studio 2022 or newer with
"Desktop development with C++", Qt 6.8 or newer for MSVC, Python 3 and Git. Then
run this in the project folder:

```
powershell -ExecutionPolicy Bypass -File build.ps1
```

The app is then `build\vcpilot-gui\bin\vcpilot-gui.exe`. The folder `build\vcpilot-gui` has everything it needs, so
you can move it, for example to `%LOCALAPPDATA%\Programs`. Start the app once
after moving it, so that Windows starts it from the new place.

## Use it

- **Add a widget** on the Widgets page and save it. It appears on the desktop.
- **Drag it** to move it. It snaps to screen edges and other widgets, and it
  remembers its place, also after a restart. If its monitor is off, it waits on
  the main screen and goes back later.
- **Right click it** to edit it, lock its position, keep it above other windows,
  or hide it.
- **Closing the window** leaves the widgets running. Quit from the icon next to
  the clock.
- The first widget turns on "Start with Windows". You can change that in
  Settings.

### Switching inputs

The editor shows which input the monitor reports now. "Try it" switches to
another input and comes back after 10 seconds, which is the safe way to find out
what your monitor understands. Some monitors use their own numbers instead of
the standard ones: choose "Other number" for those.

After a switch the monitor may ignore the computer until you switch back with
the button on the monitor.

### If a monitor does not respond

Some monitors miss commands now and then. The app tries again by itself and
tells you if that did not help. If a monitor never responds, check that DDC/CI
is turned on in its own menu.

Standby and power off are left out on purpose, because they can hang a monitor
until its power is cut.

## Develop

Settings and widgets are in `%LOCALAPPDATA%\vcpilot-gui\settings.json`.

| Option | Effect |
| --- | --- |
| `--demo` | Use simulated monitors, with separate settings |
| `--background` | Do not open the main window |
| `--config <folder>` | Keep the settings in another folder |

`build.ps1 -Test` also runs the unit tests.

libvcpilot only supports Windows. On Linux the app builds with simulated
monitors, which is enough to work on the user interface:

```
cmake -S . -B build/linux -DCMAKE_PREFIX_PATH=<Qt folder> -DVCPILOT_GUI_BUILD_TESTS=ON
cmake --build build/linux
ctest --test-dir build/linux
```

| Folder | Content |
| --- | --- |
| `src/monitors` | Talking to monitors, each on its own thread |
| `src/widgets` | Widgets, their place on the desktop, and their windows |
| `src/app` | Settings, tray icon and starting with Windows |
| `qml` | The user interface |

## Licence

MIT
