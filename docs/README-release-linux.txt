JADE EMPIRE (XBOX) - RECOMPILED, LINUX BUILD
An unofficial native Linux port of the original Xbox version of Jade Empire.
https://github.com/jeremybris/JadeEmpire-Recompiled

This download contains NO game code and NO game data. You need your own copy of the game:
a disc image (.iso) of "Jade Empire (USA, Europe) (En,Es,It)" for the original Xbox, made from your own disc.
Not affiliated with or endorsed by BioWare, Electronic Arts or Microsoft.


HOW TO START

1. Extract the whole archive into a folder you can write to:  tar -xf JadeEmpire-Recompiled-*-Linux-x64.tar.xz
2. Copy your disc image (.iso) into the "assets" folder.
3. Start JadeEmpire (from a terminal: ./JadeEmpire).

The FIRST start translates the game's code from your disc image for your PC. A progress window
shows while it works; it takes a few minutes and happens only once.

Only the release named above is supported. Other discs (other regions, the Limited Edition,
the PC version) will not work.


REQUIREMENTS

A 64-bit x86 Linux with glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36, SteamOS 3 and later).
A graphics card and driver with Vulkan 1.3. X11 or Wayland. About 9 GB of free space including your
disc image.

If the archive has no "compiler/llvm" folder, the first start needs Clang and LLD from your system:
  Ubuntu / Debian:  sudo apt install clang lld
  Fedora:           sudo dnf install clang lld
  Arch:             sudo pacman -S clang lld


CONTROLS

A controller works as on the console. The keyboard always works too:

  W A S D ............ left stick          I J K L ........... right stick
  Arrow keys ......... D-pad               Enter / Backspace . START / BACK
  Space, E, Q, R ..... A, B, X, Y          1, 2 .............. White, Black
  Z, C ............... left, right trigger F, V .............. stick clicks


GRAPHICS SETTINGS

Choose "Video Settings" in the game's Options list, or press F1 at any time.
Display mode, resolution, aspect ratio (4:3, Widescreen or Stretch), vertical sync, frame rate
limit, render scale, anisotropic filtering, bloom quality (Off, Original, High, Very high),
sharper enlarged textures (crisper logo and menu text; off by default), HDR output with white
and peak brightness (needs HDR on for the display in your desktop's settings), frame rate
counter, skip intro videos, language (English, Spanish and Italian are on the disc; the other
entries play in English; the first start takes your computer's language; a change takes effect
at the next start). The renderer is always Vulkan on Linux.
"Save" keeps them in settings.toml beside the executable. "Default" puts every setting of the
menu back to what a new install has.


WHERE THINGS ARE

  hdd/E/UDATA/4d53006d/ .. your save games
  hdd/Z/ ................. the game's own cache, about 430 MB (safe to delete)
  settings.toml .......... your settings
  logs/jadeempire.log .... the log of the last run
  shadercache/ ........... compiled shaders (safe to delete)
  JadeEmpire.so .......... the game's code, translated on your PC at the first start

Keep JadeEmpire, libdxcompiler.so and the compiler and assets folders together.
Saves are the same files as the Windows build's: copy "hdd" across to carry on.


KNOWN ISSUES

This is an early port, and the Linux build is new: it has been run on a software Vulkan driver
(llvmpipe) under X11 only, through the title screen, the menus, a new game and the first fight.
A real graphics card, Wayland, controllers, HDR and the game's network features are untested.
- The game was made for 30 frames a second. 60 has been used; higher limits are unchecked.
- Widescreen keeps the HUD and menus in shape by rules tuned on the opening screens.
- "Quit Game" in the pause menu closes the game instead of returning to the title screen.

Under RecompLauncher (recomplauncher.com) all of the above are in the "recompdata" folder instead.
The launcher asks for your disc image, so nothing goes in "assets".

To use a disc image where it is, without copying it:  ./JadeEmpire --game "/path/Jade Empire.iso"

To report a problem, describe where you were and attach logs/jadeempire.log:
https://github.com/jeremybris/JadeEmpire-Recompiled/issues


CREDITS AND LICENCES

Built on Xbox XBE Recomp by TGP482 (MIT): https://github.com/TGP482/XboxXBE-Recomp
The libraries built into the program are listed in compiler/THIRD_PARTY.txt. When the compiler
folder holds Clang and LLD, they are from the LLVM project (compiler/llvm/LLVM-LICENSE.txt).
libdxcompiler.so is Microsoft's DirectX Shader Compiler. This port's own code is MIT licensed
(LICENSE.txt). Jade Empire belongs to its owners.
