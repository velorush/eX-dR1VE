eX-dR1VE 1.8   /   Windows x64 portable
Genesis (Mega Drive) and Sega Saturn

QUICK START
Extract the whole ZIP to a writable folder such as C:\Games\eX-dR1VE.
Keep the DLLs and ffmpeg.exe next to eX-dR1VE-1.8.exe. Run eX-dR1VE-1.8.exe.
A 64-bit Windows 10 or 11 PC with an OpenGL 3.0 desktop graphics driver is
the target. No installer or online account is needed.
Startup goes directly to the console menu or a game passed on the command line.

NEW IN 1.8
Press Esc during gameplay to open the game menu. The main screen shows this
shortcut below the console names. Gamepad notifications appear on that row.
Press F4 to choose Sony PVM, Arcade, Home TV, Studio or Off. Press Shift+F3
to cycle through the four CRT styles. F3 toggles the chosen style on and off.
The choice is saved in Display.cfg. Older settings start with Sony PVM.

DESKTOP SHORTCUT
The eX monogram is embedded in the EXE at ten sizes. Use System > Desktop Link
after extracting the complete package. This creates a new shortcut pointing to
the embedded icon. It requires no separate icon file. Unpin shortcuts to older
versions if they still show the old disc. To check a shortcut, open Properties
and check that Target ends with eX-dR1VE-1.8.exe. After moving the portable
folder, remove the old shortcut and use Desktop Link again.

The recorder uses a compact recording-only build of FFmpeg. Keep the included
ffmpeg.exe beside the application.

Select Exit on the main screen or Esc > Exit Program while playing.
With a game open, select Exit again to confirm or Esc to cancel. Save
your progress first. An active recording is finalized when you exit.

Press F3 to toggle the selected CRT effect for games and menus. The Esc overlay and
notices stay sharp and are excluded from video capture.

Genesis Hardware Accuracy works without a BIOS. Saturn Hardware Accuracy
needs a supported regional dump. Use System > Import BIOS to select your
own raw image. It is checked and copied to the portable BIOS directory.
If you have no Saturn BIOS, select System > Standard > Yabause.

CHROME AND NIGHT SKYLINE
The main menu has a night harbor, animated stars and clickable F1-F12 keys.
During play press Esc for a pause overlay. Use Up and Down to choose an
action. Left and Right cycle the ten slots. Enter or Start selects. Press
Esc again to resume. A controller Guide button works when passed to SDL.

Choose Capture Video to return to the game and start recording. Press
Esc again to pause the clip and select Stop Capture to finalize it. Resume
continues the same clip. The main menu's Captures icon opens the folder.
F11 or Alt+Enter toggles desktop fullscreen. Both Display and the pause
overlay have a fullscreen button. The 4:3 image stays centered.

HARDWARE ACCURACY
Select System > Hardware Accuracy before opening a game. The choice is
saved in Display.cfg. Standard stays the default. During play use F1 to
open System. Reopen the game to apply changes. Ctrl+R resets the running
emulated machine without changing profiles. Save your progress first.

Press F10 to see the active profile, core, region, work RAM, frame size,
target refresh rate and audio rate. The speed reading compares emulated
frames per second over the last completed interval with the core's target.
It does not measure monitor refresh, game logic speed or input delay.
Menus pause the game. Press F10 again to return. The log lists settings
requested by the core, timing and session totals.

The Hardware Accuracy profile uses separate HW- state files for each game.
The ten Standard slots keep their existing names. In-game battery saves are
shared within each core. Back up your Saves and States folders when updating.
To upgrade from 1.2 through 1.7, extract into a new folder. Copy your BIOS, Saves,
States, Pad-*.cfg and Display.cfg into it while the emulator is closed.
Leave the new executable, DLLs and recorder together.

WINDOWS SIGNATURE
This test EXE has a self-signed SHA-256 Authenticode signature and a
DigiCert timestamp. The timestamp establishes when the signature existed.
Windows cannot verify the publisher through a public certificate authority.
SmartScreen may still warn. Do not install a test certificate into a trusted
store or turn off protection. Check the ZIP against the separately published
SHA-256 before use. From PowerShell in the extracted folder you can also run

  Get-FileHash .\eX-dR1VE-1.8.exe -Algorithm SHA256

Compare the result with SHA256SUMS.txt. The manifest also covers the
included runtime binaries. The EXE signature does
not cover other files. Hashes check integrity and are no antivirus verdict.

MENU CONTROLS
Use the arrow keys or player one's D-pad or left stick. Press Enter or
Start to select. Esc goes back. Click the chrome cartridge for Genesis or
the disc for Saturn. The Windows file chooser uses the mouse or keyboard.
The lower row opens Display, Controls, System, Captures and Exit.
System contains the Saturn core selector, BIOS status and Genesis pad type.
During a game, F1 opens the main menu. Pick Resume to continue your game.

Click a console or drag an extracted game file into the window. Keep paths
short. Plain ASCII paths are safest for older cores. Use one game per load.

  Genesis    .bin .md .gen .smd
  Saturn     .cue with its referenced tracks, .chd, .ccd with its image,
             or .iso with Yabause. For a BIN/CUE disc always open the CUE.

For Forged Hammer, select the extracted Genesis BIN or open FORGED.CUE.
Keep FORGED.BIN with its CUE so the game can read all audio tracks.
No games or console firmware are bundled.

SATURN BIOS
Use System > Import BIOS to select your own raw 512 KiB file. A supported
dump is recognized by content and copied with the expected name. The
original stays where it is. Reopen the disc after importing. Keep BIOS
next to the EXE when moving the portable folder. Files in BIOS are never
overwritten by the importer. Manually move any invalid files out first.
No firmware is bundled or downloaded. The System menu checks each known file on entry and again when
you select the profile. OK indicates the expected 512 KiB size and MD5.
A dash indicates missing or unreadable firmware. An INVALID entry must
be corrected or moved out of BIOS before using Hardware Accuracy. Only
the BIOS required for your game is needed. Known identifiers follow.

  BIOS\mpr-17933.bin     US / Europe   3240872c70984b6cbfda1586cab68dbe
  BIOS\sega_101.bin      Japan         85ec9ca47d8f6807718151cbcca8b964

Beetle detected Forged Hammer v037 as a US disc. Use mpr-17933.bin for it.
MANTIDAE v20 also selects the US BIOS. In Standard mode, Auto tries Beetle
when a BIOS file is present. If Beetle cannot load the disc, Auto tries
Yabause with emulated firmware. Pick Beetle explicitly to prevent fallback.
The window title shows the active core. Yabause has reduced compatibility.
Save data is core-specific. Exit normally to let the core finish writing it.
Back up Saves before changing cores. Give different games distinct filenames.

KEYS
  F12, Ctrl+O  Open a game                 F1           Main menu / resume
  Esc          Game menu / resume or back from a submenu
  F2           Check or remap controllers  F3           Toggle CRT
  Shift+F3     Next CRT style
  F4           Display controls            F5           Start / finish MP4
  F6           Save to selected slot       F7           Next slot
  F8           Load selected slot          F9           Save States menu
  Shift+F7     Previous slot               F10          Diagnostics
  P            Pause / resume              Ctrl+R       Console reset
  F11          Fullscreen                  Alt+Enter    Fullscreen

SAVE STATES
Open a game, then press F9 or choose Save Slots on the Esc overlay. Each
tile has a slot number and an image when saved. Select a tile by clicking
or using the arrows. F6 immediately replaces the selected slot. F8 loads
it and resumes play. On the controller, press Start on a tile to focus
Save for an empty slot or Load for a filled slot, then confirm the action.
Open Folder to see the files. F7 advances one slot and Shift+F7 goes back.

Each game has ten disk slots per core and profile in States next to the EXE.
The name contains the core number, a game fingerprint and 01 to 10. HW-
marks Hardware Accuracy slots. Reopen the same game with the same core and
profile, then select the slot to continue. The initial slot is 01.
Saves holds the separate in-game battery data. Keep both folders.

This bundle includes an experimental fixed-format Yabause build. Its disk
states are specific to this build, renderer and platform. Old session-only
Yabause slots cannot be recovered. Avoid replacing DLLs. A third-party
core that reports session-only support gets temporary slots labeled SESSION.
Keep in-game saves, especially before changing versions or disc images.
Only use trusted states from your own system.

USB CONTROLLERS
Plug in up to two pads. SDL handles hot-plugging. Check the live Sega
labels on F2. Use Remap for arcade sticks and generic USB gamepads.
Press each requested control once. Release the buttons and D-pad, let
go of the triggers and center the sticks. When the next label appears,
press the next control. Holding an input keeps the remapper waiting.
Space keeps the default for an input. Esc cancels. Profiles are keyed by
device GUID, so identical models can share the same saved profile.
Keyboard also controls player one. A three-button Genesis pad is available
in the System menu for older games. The default is six buttons.

  Sega input       Keyboard             Xbox-style pad
  Direction        Arrow keys           D-pad or left stick
  A / B / C        Z / X / C            X / A / B
  X / Y / Z        A / S / D            LB / Y / RB
  Saturn L / R     Q / E                LT / RT
  Start            Enter                Start / Menu
  Genesis Mode     Right Shift          Back / View

GAME-ONLY RECORDING
Press F5 during play. Press F5 again to finish. Wait for the Saved message.
The Captures icon opens the folder. The filenames use local time.
The game image is rendered into a 960 x 720 target during capture, even
in fullscreen. It includes the game HUD and the selected display effect.
Menus, desktop, title bar, REC indicator, microphone and PC audio are excluded.
The encoder receives one frame per emulated frame plus the core's stereo PCM.
It writes H.264 (x264, CRF 16, 4:2:0) and AAC stereo at a target 192 kb/s.
Pausing or opening the menu suspends recording. Switching games, closing
normally or a timing change ends the clip. Force quitting can lose a clip.
Encoding is CPU intensive. A slow system may slow play to preserve frames.
For problems check Encoder.log and eX-dR1VE.log in the application folder.

HARDWARE ACCURACY DETAILS
Hardware Accuracy uses the upstream GX and Beetle cores. It checks that the required
options are available and requested, then checks work RAM, region, timing
and audio rate before play. The core controls CPU execution, memory maps,
VDP/VRAM, regional timing, cartridge banking and disc access. A settings
check cannot confirm the exact timing of every chip or the analog output.
No frame skipping, run-ahead or automatic speed boosts are added.

Genesis Plus GX
- Mega Drive hardware with automatic region and VDP timing. CPU at 100%.
- 64 KiB work RAM. Address errors on. Forced bus acknowledgement off.
  Illegal accesses can halt software that continues in Standard mode.
- Original sprite limits, normal vertical scrolling, double-field output
  for interlaced content and no extra NTSC filter in the core.
- Nuked YM2612, stereo, Model 1-style low-pass filter at 60%.
- No CD add-on or lock-on. GX handles board-specific mapping. Files larger
  than 32 MiB are rejected. The tested 16 MiB Forged Hammer image uses
  SEGA SSF bank switching. It requires compatible cartridge hardware.

Beetle Saturn
- Verified original regional BIOS only. No fallback to Yabause.
- Automatic region, full SH-2 caches and exact CPU interleave. SH-2, SCU
  and SCSP JIT disabled. 2 MiB work RAM. No expansion cart or MPEG card.
- Stock VDP1 mesh, weave deinterlacing, no horizontal blend. Disc timing
  stays with Beetle. Whole-disc caching disabled. Open CUE, CHD or CCD.
- For games that require a RAM or ROM expansion, use Standard with Beetle.
  Standard keeps the previous Saturn core choice, including Auto fallback.

DISPLAY
Arcade uses a staggered phosphor mask and strong scanlines. Home TV softens
edges and spreads color horizontally. Studio sharpens detail and uses fine
vertical stripes with scanlines that vary with brightness. All four styles
share the Scanlines, RGB Split and Bloom controls. Off shows original pixels.
The PVM shader ports VeloRush RC8 game.html's mode 1 and emissive light pass
to desktop GLSL. Scanlines and RGB split start at 80% and bloom at 43%,
matching that source. The game's time-of-day signal is fixed to daylight.
Video uses a 4:3 viewport. No run-ahead, overclock or frame skip is added.

TEST NOTES
See Source/TESTS.txt in the GitHub package for results. Hardware Accuracy is a
stricter software profile. It has not been validated against physical consoles.
The Windows build was cross-compiled. Gameplay checks used Linux and virtual
controllers. See Licenses for upstream terms. Genesis Plus GX carries a
noncommercial restriction. Publish the corresponding source with the binaries.
