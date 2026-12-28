<img src="docs/ex.png" alt="eX" width="88" align="right">

# eX-dR1VE 1.8

A portable Genesis / Mega Drive and Saturn emulator for 64-bit Windows. It opens directly to the console selector. You can play with a USB controller, choose from four CRT filters and record gameplay with stereo audio.

![Main menu with Genesis and Saturn selectors](docs/menu.png)

## Start playing

1. Download a portable ZIP from [Releases](https://github.com/velorush/eX-dR1VE/releases). **Code → Download ZIP** contains the source tree. The instructions below describe version 1.8.
2. Extract everything to a writable folder. Keep the four DLLs and `ffmpeg.exe` next to **`eX-dR1VE-1.8.exe`**.
3. Launch **`eX-dR1VE-1.8.exe`**. Choose a console or drop an extracted game onto the window. For a Saturn BIN/CUE disc, open the CUE file.
4. To create a desktop shortcut, select **System → Desktop Link**. The shortcut uses the embedded eX icon. If upgrading, replace shortcuts pinned to an earlier build.

Windows 10 or 11 x64 and a desktop OpenGL 3.0 driver are required. The Windows application has a self-signed, timestamped signature. Windows may show an unknown-publisher warning. Use the checksums included with your download. The [1.8 hashes](SHA256SUMS.txt) apply only to that version.

Games and console firmware are supplied by the player. For Saturn without a BIOS, use **System → Standard → Yabause**. Beetle Saturn requires a supported original BIOS dump imported through **System → Import BIOS**. Hardware Accuracy is an emulation profile. Exact equivalence with a physical console has not been established.

## Picture settings

Press **F4** to choose a CRT style. Sony PVM is the default. Arcade has a bold slot mask, Home TV blends colors for a warmer picture, and Studio uses a fine grille and sharper edges. All four have adjustable scanlines, RGB split and bloom. The filter applies to menus, gameplay and game recordings. Press **Esc during play** to open the game menu.

![Display settings](docs/display.png)

## Quick controls

| Key | Action |
| --- | --- |
| Esc | Pause, save, load, record, resume or exit |
| F1 / F2 | Main menu / controller setup |
| F3 / F4 | Toggle the selected CRT / display settings |
| Shift+F3 | Next CRT style |
| F5 | Start or finish an H.264 MP4 with game audio |
| F6 / F8 | Save / load the selected slot |
| F7 / Shift+F7 | Next / previous slot |
| F9 | Browse ten slots per game |
| F10 | Diagnostics |
| F11 / F12 | Fullscreen / open game |

The recorder excludes the desktop and emulator menus. Opening the pause menu suspends recording. Back up `Saves` and `States` before updating. See the [user guide](README.txt) for supported formats, controller mapping, firmware and save compatibility.

## Source and credits

The [frontend](Source/src) uses SDL2, OpenGL and the libretro API. The emulator cores are Genesis Plus GX, Beetle Saturn and a modified Yabause. The included FFmpeg build uses x264 and AAC for recording. See the [build instructions](Source/BUILD.txt), [test notes](Source/TESTS.txt) and [component licenses](Licenses/).

Genesis Plus GX carries a noncommercial restriction. Third-party components retain their own licenses. This project is independent of Sega and Sony.
