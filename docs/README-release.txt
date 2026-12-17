JADE EMPIRE (XBOX) - RECOMPILED
An unofficial native Windows port of the original Xbox version of Jade Empire.
https://github.com/jeremybris/JadeEmpire-Recompiled

This download contains NO game code and NO game data. You need your own copy of the game:
a disc image (.iso) of "Jade Empire (USA, Europe) (En,Es,It)" for the original Xbox, made from your own disc.
Not affiliated with or endorsed by BioWare, Electronic Arts or Microsoft.


HOW TO START

1. Extract the whole zip into a folder you can write to, for example C:\Games\JadeEmpire
   (not Program Files).
2. Copy your disc image (.iso) into the "assets" folder.
3. Start JadeEmpire.exe.

The FIRST start translates the game's code from your disc image for your PC. A progress window
shows while it works; it takes a few minutes and happens only once. No other software is needed.

Windows may show "Windows protected your PC" because the program is not code-signed:
click "More info", then "Run anyway". If JadeEmpire.exe is missing after extracting, your
antivirus removed it: restore it and extract again.

Only the release named above is supported. Other discs (other regions, the Limited Edition,
the PC version) will not work.


REQUIREMENTS

Windows 10 or 11, 64-bit. A graphics card with Direct3D 12, Direct3D 11 or Vulkan.
About 9 GB of free space including your disc image.


CONTROLS

An Xbox-style controller works as on the console. The keyboard always works too:

  W A S D ............ left stick          I J K L ........... right stick
  Arrow keys ......... D-pad               Enter / Backspace . START / BACK
  Space, E, Q, R ..... A, B, X, Y          1, 2 .............. White, Black
  Z, C ............... left, right trigger F, V .............. stick clicks


GRAPHICS SETTINGS

Choose "Video Settings" in the game's Options list, or press F1 at any time.
Display mode, resolution, aspect ratio (4:3, Widescreen or Stretch), vertical sync, frame rate
limit, render scale, anisotropic filtering, renderer, bloom quality (Off, Original, High,
Very high), sharper enlarged textures (crisper logo and menu text; off by default),
HDR output with white and peak brightness (needs HDR on in Windows; Direct3D 12 or Vulkan),
frame rate counter, skip intro videos, language (English, Spanish and Italian are on the disc;
the other entries play in English; the first start takes your computer's language; a change
takes effect at the next start).
"Save" keeps them in settings.toml beside the exe. "Default" puts every setting of the menu
back to what a new install has.


WHERE THINGS ARE

  hdd\E\UDATA\4d53006d\ .. your save games
  hdd\Z\ ................. the game's own cache, about 430 MB (safe to delete)
  settings.toml .......... your settings
  logs\jadeempire.log .... the log of the last run
  shadercache\ ........... compiled shaders (safe to delete)

Keep JadeEmpire.exe, its DLLs and the compiler and assets folders together.


KNOWN ISSUES

This is an early port. Only the opening area has been played; later areas are untested.
- The game was made for 30 frames a second. 60 has been used; higher limits are unchecked.
- Widescreen keeps the HUD and menus in shape by rules tuned on the opening screens.
- "Quit Game" in the pause menu closes the game instead of returning to the title screen.

No sound? The game plays on Windows' default playback device. Check that it is the one you
are listening on (Settings > System > Sound) and that "Jade Empire" is not muted in the volume
mixer while the game runs. The "audio:" lines in the log name the device and its volume.

Under RecompLauncher (recomplauncher.com) all of the above are in the "recompdata" folder instead, and
compiled shaders in recompdata\cache\shaders. The launcher asks for your disc image, so nothing goes
in "assets". Files from an earlier zip install are not moved: copy "hdd" and "settings.toml" into
"recompdata" yourself to keep your saves and settings.

To use a disc image where it is, without copying it:  JadeEmpire.exe --game "D:\path\Jade Empire.iso"

To report a problem, describe where you were and attach logs\jadeempire.log:
https://github.com/jeremybris/JadeEmpire-Recompiled/issues


CREDITS AND LICENCES

Built on Xbox XBE Recomp by TGP482 (MIT): https://github.com/TGP482/XboxXBE-Recomp
The compiler folder holds Clang and LLD from the LLVM project (compiler\LLVM-LICENSE.txt) and
the libraries listed in compiler\THIRD_PARTY.txt. dxcompiler.dll and dxil.dll are Microsoft's
DirectX Shader Compiler. This port's own code is MIT licensed (LICENSE.txt).
Jade Empire belongs to its owners.
