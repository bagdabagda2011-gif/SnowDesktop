<p align="center">
  <img src="docs/assets/banner.png" width="100%" alt="SnowDesktop • Six seasons for Windows">
</p>

<p align="center">
  <strong>English · <a href="README.ru.md">Русский</a></strong>
</p>

<p align="center">
  <a href="https://github.com/bagdabagda2011-gif/SnowDesktop/releases/download/v0.4.2/SnowDesktop-v0.4.2-x64.zip"><strong>↓ Download 0.4.2 · Windows x64</strong></a>
  &nbsp; · &nbsp; <a href="https://github.com/bagdabagda2011-gif/SnowDesktop/releases/tag/v0.4.2">Release v0.4.2</a>
  &nbsp; · &nbsp; <a href="https://github.com/bagdabagda2011-gif/SnowDesktop/releases/download/v0.4.2/SHA256SUMS.txt">SHA-256</a>
</p>

**SnowDesktop** brings six interactive effects to your Windows desktop. Snow settles on icons, rain collects in puddles, and a flick of the mouse scatters leaves and petals. The app runs from the system tray and leaves your wallpaper and files untouched.

<table>
  <tr>
    <td width="50%" align="center"><img width="100%" src="docs/assets/snow.gif" alt="Roll a snowball and knock over a snowman"><br><strong>Snow</strong><br><sub>Roll a snowball and knock over a snowman</sub></td>
    <td width="50%" align="center"><img width="100%" src="docs/assets/rain.gif" alt="Sweep the pointer through a puddle"><br><strong>Rain</strong><br><sub>Sweep the pointer through a puddle</sub></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img width="100%" src="docs/assets/autumn.gif" alt="Scatter a pile of fallen leaves"><br><strong>Autumn leaves</strong><br><sub>Scatter a pile of fallen leaves</sub></td>
    <td width="50%" align="center"><img width="100%" src="docs/assets/sakura.gif" alt="Send petals swirling into the air"><br><strong>Cherry blossoms</strong><br><sub>Send petals swirling into the air</sub></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img width="100%" src="docs/assets/dandelions.gif" alt="Watch seeds float on rising air"><br><strong>Dandelions</strong><br><sub>Watch seeds float on rising air</sub></td>
    <td width="50%" align="center"><img width="100%" src="docs/assets/fireflies.gif" alt="Move the pointer through a swarm of lights"><br><strong>Fireflies</strong><br><sub>Move the pointer through a swarm of lights</sub></td>
  </tr>
</table>

<sub>All six GIFs show the 0.4.2 engine in test scenes. The landscapes are demonstration backdrops.</sub>

**Switch effects** by right-clicking the tray snowflake and choosing **Сезон** (Season), or open **Общие → Сезон** in settings. Each mode remembers its weather and physics settings. Switching clears the current layer.

## Getting started

If an older copy is running, quit it from the tray first. **All six modes target 60 FPS by default**, even when the mouse is still. Turn on **Производительность → Адаптивный FPS** for the previous idle and battery limits.

1. Download the ZIP above, extract it and run **SnowDesktop.exe**. No installation, administrator privileges or internet connection are required. The executable is unsigned. To verify the download, compare `Get-FileHash .\SnowDesktop-v0.4.2-x64.zip` in PowerShell with the linked SHA-256 file.
2. Press **Win + D** to see the desktop. By default, snow falls behind ordinary windows. Choose **Поверх окон** in the tray menu to draw above windows. **Накопление на окнах** controls whether material settles on window tops in either mode.
3. Find the blue snowflake in the system tray, including the hidden icons menu. Left-click for settings. Right-click to pause, clear the snow, switch modes or quit. Closing settings leaves the snow running.

**The app interface is in Russian.** To build a drift quickly, open **Погода** (Weather), choose **Сильный снегопад** (Heavy snow), then set **Физика → Накопление** (Physics → Accumulation) to 300–400%.

## Make your first snowball

Hold **Shift** and press the left mouse button inside a drift. Drag along the snow to collect it. The ball grows as it cuts a channel through the drift. Lift it clear, flick toward a visible icon and release **before** contact. The throw uses roughly the last tenth of a second of mouse movement.

To build a snowman, place a smaller ball near the center of a larger one. Hold still briefly before releasing. Repeat with a third, smaller ball.

| Default input | Action |
| --- | --- |
| Move the pointer | Stir falling snow and carve tracks |
| Shift + left drag | Roll or pick up a snowball, splash water or scatter leaves, petals and seeds |
| Release the left button | Throw or place the ball |
| Shift + right-click | Clear the material from an object |
| Ctrl + Shift + left drag | Shovel snow |
| Ctrl + Alt + S | Toggle interaction |

Change bindings under **Управление** (Controls). If you choose the right button for rolling, the left button clears snow. Unused clicks pass through to Windows. In the above-windows mode, a snow gesture can take priority over an application shortcut where snow is present. Toggle interaction off when working with files.

<details>
<summary><strong>Settings preview and menu translations</strong></summary>

![Season-specific controls in the Russian settings window](docs/assets/season-settings.png)

| Menu | What you can change |
| --- | --- |
| Общие · General | Season, overlay placement, window accumulation, display and startup |
| Погода · Weather | Five weather presets per season, particle size, count, wind and turbulence |
| Физика · Physics | Gravity, density, stickiness, depth, accumulation and melting |
| Взаимодействие · Interaction | Throw strength, pointer sensitivity and interaction toggle |
| Внешний вид · Appearance | Season-specific appearance and graphics quality |
| Производительность · Performance | Fixed or adaptive frame rate, battery saver, fullscreen pause and diagnostics |
| Управление · Controls | Mouse buttons, modifier keys and hotkey |

</details>

## How it works

- **Rendering.** A transparent Win32 window uses DirectComposition, Direct3D 11 and instanced HLSL shaders. Flakes vary in shape, depth, rotation and drift. DXGI requests a low-power adapter.
- **Physics.** A fixed 120 Hz step drives particles, snowballs and height fields. Steep slopes shed material. Snow falls when its support disappears. The simulation supports up to 48 snowballs and 2,048 secondary particles.
- **Windows integration.** Shell COM interfaces supply real icon positions and identities. Window events and DWM bounds track visible surfaces. The app draws its own overlay without editing desktop files.
- **Power use.** The default target is 60 FPS at rest and during interaction, even on battery. Enable **Адаптивный FPS** in **Производительность** to restore the previous 25 FPS idle cap and separate active limit. In adaptive mode you can also cap battery use at 20 FPS. Fullscreen applications can pause the simulation. Diagnostics show the frame interval and object counts.

The [0.4.2 test notes](TESTS.md) cover fixed and adaptive frame pacing. The [six-mode benchmark](docs/season-benchmark.csv) is an earlier offscreen measurement. See the [architecture guide](docs/Architecture.md) for the simulation and rendering pipeline.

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
| `build\PhysicsTests.exe` | Run standalone tests. Add `--soak` for 60 season changes and 900 simulated seconds |
| `build\PhysicsTests.exe --shell` | Simulate a throw using the current desktop layout. Requires visible icons and space for a throw. Does not move the pointer or files |
| `SnowDesktop.exe --check-graphics` | Render one hidden frame per season without loading preferences or registering input hooks. Exit code 0 means success |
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
