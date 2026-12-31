<p align="center">
  <img src="docs/assets/banner.png" width="100%" alt="SnowDesktop • Interactive snow for Windows">
</p>

<p align="center">
  <strong>English · <a href="README.ru.md">Русский</a></strong>
</p>

<p align="center">
  <a href="https://github.com/bagdabagda2011-gif/SnowDesktop/releases/download/v0.1.0/SnowDesktop-v0.1.0-x64.zip"><strong>↓ Download for Windows x64 · ZIP</strong></a>
  &nbsp; · &nbsp; <a href="https://github.com/bagdabagda2011-gif/SnowDesktop/releases/tag/v0.1.0">Pre-release v0.1.0</a>
  &nbsp; · &nbsp; <a href="https://github.com/bagdabagda2011-gif/SnowDesktop/releases/download/v0.1.0/SHA256SUMS.txt">SHA-256</a>
</p>

**SnowDesktop** brings falling snow to your Windows desktop. Let it settle on icons and pile up above the taskbar. Roll a snowball through a drift, toss it at a shortcut, or stack three snowballs to build a snowman.

<table>
  <tr>
    <td width="50%"><img src="docs/assets/roll.gif" width="100%" alt="A rolling snowball leaves a track and knocks over a snowman"></td>
    <td width="50%"><img src="docs/assets/icon.gif" width="100%" alt="A snowball sticks to the icon, then the snow is brushed off"></td>
  </tr>
  <tr>
    <td align="center"><strong>Roll and throw</strong></td>
    <td align="center"><strong>Splatter and clear</strong></td>
  </tr>
</table>

<sub>Both clips use the SnowDesktop engine in a test scene with a custom backdrop and a sample icon. Your wallpaper and shortcut images stay unchanged.</sub>

## Getting started

1. Download the ZIP above, extract it and run **SnowDesktop.exe**. No installation, administrator privileges or internet connection are required. The executable is unsigned. To verify the download, compare `Get-FileHash .\SnowDesktop-v0.1.0-x64.zip` in PowerShell with the linked SHA-256 file.
2. Press **Win + D** to see the desktop. By default, snow falls behind ordinary windows. To let it settle on their top edges, switch to **Поверх окон** in the tray menu.
3. Find the blue snowflake in the system tray, including the hidden icons menu. Left-click for settings. Right-click to pause, clear the snow, switch modes or quit. Closing settings leaves the snow running.

**The app interface is in Russian.** To build a drift quickly, open **Снегопад** (Snowfall), choose **Сильный снегопад** (Heavy snow), then set **Физика → Накопление** (Physics → Accumulation) to 300–400%.

## Make your first snowball

Hold **Shift** and press the left mouse button inside a drift. Drag along the snow to collect it. The ball grows as it cuts a channel through the drift. Lift it clear, flick toward a visible icon and release **before** contact. The throw uses roughly the last tenth of a second of mouse movement.

To build a snowman, place a smaller ball near the center of a larger one. Hold still briefly before releasing. Repeat with a third, smaller ball.

| Default input | Action |
| --- | --- |
| Move the pointer | Stir falling snow and carve tracks |
| Shift + left drag | Gather snow, lift a ball or pick it up again |
| Release the left button | Throw or place the ball |
| Shift + right-click | Brush snow off an object |
| Ctrl + Shift + left drag | Shovel snow |
| Ctrl + Alt + S | Toggle interaction |

Change bindings under **Управление** (Controls). If you choose the right button for rolling, the left button clears snow. Unused clicks pass through to Windows. In the above-windows mode, a snow gesture can take priority over an application shortcut where snow is present. Toggle interaction off when working with files.

<details>
<summary><strong>Settings preview and menu translations</strong></summary>

![Snowfall controls in the Russian settings window](docs/assets/settings.png)

| Menu | What you can change |
| --- | --- |
| Общие · General | Desktop or above-windows mode, display, start with Windows |
| Снегопад · Snowfall | Five weather presets, custom flake size, count, wind and turbulence |
| Физика · Physics | Gravity, density, stickiness, depth, accumulation and melting |
| Взаимодействие · Interaction | Throw strength, pointer sensitivity and interaction toggle |
| Внешний вид · Appearance | Snowman accessories and graphics quality |
| Производительность · Performance | Frame cap, battery saver, fullscreen pause and diagnostics |
| Управление · Controls | Mouse buttons, modifier keys and hotkey |

</details>

## How it works

- **Rendering.** A transparent Win32 window uses DirectComposition, Direct3D 11 and instanced HLSL shaders. Flakes vary in shape, depth, rotation and drift. DXGI requests a low-power adapter.
- **Physics.** A fixed 120 Hz step drives particles, snowballs and height fields. Steep slopes shed material. Snow falls when its support disappears. The simulation supports up to 48 snowballs and 2,048 secondary particles.
- **Windows integration.** Shell COM interfaces supply real icon positions and identities. Window events and DWM bounds track visible surfaces. The app draws its own overlay without editing desktop files.
- **Power use.** The default caps are 25 FPS at rest, 60 FPS during interaction and 20 FPS on battery. Fullscreen applications can pause the simulation. Diagnostics show the frame interval and object counts.

In one 36-second run at 1920×1080 on Intel UHD, the app used about **56 MiB** of working memory and rendered **25 FPS at rest** and **59–60 FPS during simulated motion**. Battery limiting was disabled for that run. See the [raw measurements](Measurements.txt) and [test notes in Russian](TESTS.md) for scope and limitations.

## Local data

The executable runs on its own. Preferences and the latest session log live in `%LOCALAPPDATA%\SnowDesktop`. Snow resets between sessions. Optional startup is off by default. Enabling it creates a SnowDesktop value under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. Disable startup before moving the executable, then enable it again at its new location.

## Build and test

Use Visual Studio with Desktop development with C++, the x64 MSVC toolchain, Windows SDK, CMake and Ninja. The release was built with Visual Studio 18 Community.

```bat
build.bat
```

This builds Release, runs CTest and copies the portable files to `portable\`. Close any running copy from that directory before rebuilding. Use `build.bat release` to package a separate copy under `dist\`.

| Command | What it does |
| --- | --- |
| `build\PhysicsTests.exe` | Run standalone physics and startup-entry tests |
| `build\PhysicsTests.exe --shell` | Simulate a throw using the current desktop layout. Requires visible icons and space for a throw. Does not move the pointer or files |
| `SnowDesktop.exe --check-graphics` | Render one hidden frame without loading preferences or registering input hooks. Exit code 0 means success |
| `SnowDesktop.exe --settings` | Open settings at launch |
| `SnowDesktop.exe --profile` | Run for 36 seconds with simulated motion in the second half and fullscreen pause disabled |
| `SnowDesktop.exe --profile-full` | Also disable the battery cap for this run. Exit the normal instance before profiling |
| `build\SnowReview.exe` | Write 150 raw 640×360 BGRA frames to an existing `qa\` directory, without capturing the desktop |

## Known limits

- Tested on one 1920×1080 display at 100% scale. You can select one monitor or all of them. Gaps in multi-monitor layouts can hide snow. The shared render surface is limited to 16,384 pixels per axis.
- Icon geometry is estimated from Shell coordinates, size and DPI. Internal transparent margins and custom shells can cause gaps. Renaming an item can dislodge snow. Shell updates may lag.
- Window occlusion uses rectangles and only the top edges support snow. Rounded corners, translucent windows and utility panels are approximate. Fullscreen video may trigger automatic pause.
- Icon impacts use swept disk tests. Ball pairs use adaptive substeps, which can lose precision at extreme speeds. Excess snow above the floor depth limit is discarded. Accessories follow the snowman without separate rigid bodies.
- Changing displays, rebuilding graphics or restoring the shell resets the snow. Mixed DPI, Explorer restarts, extended sessions, Windows 10 and all Win+D scenarios still need broader testing.

[Release notes](CHANGELOG.md) · [Security and privacy](SECURITY.md) · [Report an issue](https://github.com/bagdabagda2011-gif/SnowDesktop/issues) · [Logo](docs/assets/logo.svg)
