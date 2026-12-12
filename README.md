# MultiMonitorTools
A utility app for Windows 11 that enhances the multi-monitor experience.

# Features

- Enable or disable virtual desktops separately for each monitor:
<p align="center">
<img src="assets/featureShowcase1.gif" alt="description" width="100%">
</p>

- Replaces the default windows virtual desktop switching animation to a customizable switching animation:
<p align="center">
<img src="assets/featureShowcase2.gif" alt="description" width="40%">
</p>

- When the mouse cursor crosses monitors, adjust its position to be physically accurate.

- Send windows to other monitors or virtual desktops with customizable hotkeys.

- Customize the tray icon for each virtual desktop to check the current virtual desktop at a glance.

# Using the app
If you haven't already, install the latest [Visual C++ Redistributable](https://aka.ms/vc14/vc_redist.x64.exe).

- Enabling/Disabling virtual desktops for a monitor:

  Select the respective monitor in `Monitor Settings` and toggle `Enable virtual desktops`.

- Setting up physically accurate cursor position when crossing monitors:

  * In windows display settings, set up the display layout to match your monitor layout, and enable `Ease cursor movement between displays`. Windows controls when the mouse cursor crosses to a different monitor, and `MultiMonitorTools` detects this transition and adjusts the cursor's location to be physically accurate.

  * In `MultiMonitorTools`, drag and drop the monitor layout to match your physical monitor layout. The default physical sizes are read from the monitors' `EDID` data, but this might not be accurate, so adjust their sizes if necessary.

  * To fine tune the monitors' geometry, toggle `Draw grid lines` to draw a grid of lines on the monitors. Fine tune your monitor layout until the grid lines align across monitors. The cursor's position will follow these grid lines.

- Customize hotkeys with the hotkey editor to:
  * Switch to another virtual desktop
  * Send a window to another virtual desktop
  * Send a window to another monitor
  * display a temporary prompt that shows the current desktop name
  * Check out the default hotkeys

# Building

### Required tools:
- MSVC from Visual Studio 2022 (toolset v143) or newer, with the "Desktop development with C++" workload
- Windows 11 SDK 10.0.22621 or newer

The above can be installed from Visual Studio's installer

- CMake 3.21 or newer. To use a Visual Studio generator, CMake must know your Visual Studio version: Visual Studio 2026 needs CMake 4.2 or newer. The CMake included with Visual Studio always does.

### Build instructions
- Clone the repository:
```
git clone https://github.com/ChonkyBuilds/MultiMonitorTools.git
```

- Setup the project with CMake:

Launch a terminal at the root location, where `CMakeLists.txt` is, and run the following:
```
cmake -S . -B build -A x64
```

This uses the newest Visual Studio installed, its default toolset and the newest Windows SDK. To choose them yourself, add any of these:
- `-G "Visual Studio 17 2022"` for a specific Visual Studio version (`cmake --help` lists them)
- `-T v143` for a specific toolset
- `-A "x64,version=10.0.26100.0"` instead of `-A x64` for a specific Windows SDK (CMake 3.27 or newer)


The configure output shows what was picked, in the line starting with `Compiler:`.

Setup takes a while since Qt6 has to be downloaded. If you already have Qt6(version >= 6.8) on your system, you can use that by setting the `Qt6_DIR` variable to where `Qt6Config.cmake` is. Qt's `msvc2022_64` build works with every supported toolset:
```
cmake -S . -B build -A x64 -DQt6_DIR="YourQt6Location/6.9.1/msvc2022_64/lib/cmake/Qt6"
```

CMake can't switch an existing `build` folder to another generator or Visual Studio version. Delete `build/CMakeCache.txt` and `build/CMakeFiles` first, or use a new folder.

- Build the project:
    - Run the following:
    ```
    cmake --build build --config Release
    ```

    - Or open the solution generated in the `build` folder (`MultiMonitorTools.slnx` for Visual Studio 2026, `MultiMonitorTools.sln` for older versions) and build with Visual Studio.

# License

This software is licensed under **GPLv3**.

# Credits
Some code are taken/adapted from the following projects:

- [https://github.com/MScholtes/VirtualDesktop](https://github.com/MScholtes/VirtualDesktop)
- [https://github.com/Ciantic/VirtualDesktopAccessor](https://github.com/Ciantic/VirtualDesktopAccessor)
- [https://github.com/GKO95/Win32.EDID](https://github.com/GKO95/Win32.EDID)

This application uses Qt6 under the GPL license. [Qt source](https://www.qt.io/download-open-source).