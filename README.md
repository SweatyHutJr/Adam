# CS2 Internal

A fully-featured internal cheat for Counter-Strike 2, written in C++ and rendered through a DirectX 11 + ImGui overlay. The overlay is a layered, click-through, topmost window that automatically tracks the CS2 client area, ensuring visuals sit exactly over the game with zero manual positioning.

## Preview
<p align="center">
  <img src="Adam/Images/4Github2.png" width="600" alt="Console menu">
</p>

<p align="center">
  <img src="Adam/Images/4Github1.png" width="600" alt="Console menu">
</p>


https://github.com/user-attachments/assets/75785b91-2429-4e2b-99ec-97cfdf10903c

---

## Features

### Combat
*   **Aimbot**: Adjustable FOV (visualized as a circle on screen) and smoothing (1.0 = instant, 15.0 = slow).
    *   Selectable activation key.
    *   Targets nearest player to crosshair within FOV.
    *   Uses cached bone positions for aim points.
    *   Includes a visibility check (only aims if spotted by another player) to prevent locking through walls.
*   **Triggerbot**: Auto-fires when the crosshair is on an enemy with adjustable timing and team checks.
*   **Anti-Aim**: Fully working "Turn Around" mode.
    *   Includes Pitch and Yaw offset sliders.
    *   Built-in **Movement Fix** so W/A/S/D movement remains relative to your real camera (preventing walking in circles).
    *   Bypasses server `mdx/mdy` validation via real-time sensitivity calibration.

### ESP (Extra Sensory Perception)
*   2D box ESP sized to player height.
*   Health bar with red→green gradient.
*   Player name (cached, no per-frame RPM).
*   Distance in meters.
*   Full skeleton (22 bones, drawn from cached bone array).
*   Head dot indicator.
*   Optional team check to skip teammates.

### Visuals
*   **Third Person**: Selectable activation key and customizable distance/FOV slider.
*   **FOV Changer**: Customizable FOV from 50-200.
*   **Live ImGui Menu**: Sleek tabbed interface with a modern dark theme. Toggle menu with **INSERT** key. Shows live FOV and smoothing values as you adjust them.

### Movement
*   **Bunnyhop**: Hold **SPACE** to auto-bhop.

---

## Technical Details

*   **Hooking**: Uses **MinHook** for precise, stable hooking of `CreateMove`, `ValidateInput`, and rendering functions.
*   **Overlay**: `WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE` — click-through, never steals focus, and sits above the game.
*   **Window Tracking**: Overlay repositions only when the game window moves/resizes (avoids waking DWM every frame).
*   **Caching**: Entity list, controllers, pawns, names, teams, and bone array pointers are cached and refreshed every 3 seconds (or on demand). Bone positions are batch-read in a single `ReadProcessMemory` call per player instead of 22 separate reads.
*   **Pruning**: Caches are pruned of dead pawns each refresh to prevent stale pointers.
*   **World-to-Screen**: Standard view-matrix projection with screen-bounds culling before drawing.
*   **Graceful Teardown**: On F11 or DLL unload, ImGui, D3D11, the overlay window, the window class, and the console are all released in order.

---

## Build

*   **Visual Studio 2022** (x64)
*   **C++17** or later
*   DirectX 11 SDK (bundled with Windows SDK)
*   ImGui (DX11 + Win32 backends)
*   Linked against `d3d11.lib`, `dxgi.lib`

---

## Installation

### Prerequisites
*   **[Extreme Injector v3.7.2](https://github.com/master131/ExtremeInjector)** (or any manual map injector).
*   **Anti-Aim.dll** from the Releases page.

### Steps
1. Launch Counter-Strike 2. **You must inject while in-game** (injecting at the main menu will not work).
2. Ensure the game is running in Windowed or Windowed Fullscreen mode.
3. Open Extreme Injector and select `cs2.exe`.
4. Select `Anti-Aim.dll`.
5. Set the injection method to **Manual Map**.
6. Click Inject.
7. *Note: If ESP doesn't automatically appear, press F11 to unload the DLL, then inject again while in-game.*

---

## Notes & Troubleshooting

*   **Offsets**: Offsets live in `offsets.h`, `client_dll.hpp`, and `buttons.h`. These must be updated manually after CS2 patches. 
*   **DLL Scrambling**: Do not scramble the DLL, as it will likely crash the game.
*   **Crashes**: If the game crashes while the DLL is *not* scrambled, your offsets are outdated.
*   **Windows Defender**: Defender will likely flag Extreme Injector. You must add an exception when the notification appears (select "allow on device"). If it is still removed, temporarily disable real-time protection.
*   **Overlay rendering**: The overlay uses a color-keyed layered window; the render target is cleared to `(0,0,0,0)` so only ImGui draw data is visible.
*   **Console menu**: ASCII-only so it renders correctly regardless of code page.

---

## Roadmap
*   [ ] Chams

> **Disclaimer:** For educational and research purposes only. Using cheats in CS2 will result in a VAC ban. Use at your own risk.
