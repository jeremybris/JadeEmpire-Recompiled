#!/bin/sh
# Configures and builds the port on Linux. Output: JadeEmpire in the folder above tools, with libdxcompiler.so and the
# compiler folder it needs. Intermediate files stay in jade/out/build/linux-release (or $JADE_BUILD_DIR). Needs clang,
# lld, cmake, ninja, git and the development packages SDL builds against (X11, Wayland, ALSA/PulseAudio/PipeWire);
# README.md lists them. Run it again after changing the sources.
set -e
root="$(cd "$(dirname "$0")/.." && pwd)"
if [ ! -f "$root/jade/assets/default.xbe" ]; then
    echo "jade/assets/default.xbe is missing: extract it from your disc image first:"
    echo "  python3 tools/xiso.py extract <your disc image.iso> jade/assets"
    exit 1
fi
# the executable finds the game through an assets folder beside it: a link to the project's own
[ -e "$root/assets" ] || ln -s jade/assets "$root/assets" 2>/dev/null || true
cd "$root/jade"
build="${JADE_BUILD_DIR:-out/build/linux-release}"
[ -f "$build/build.ninja" ] || cmake --preset linux-release -B "$build"
cmake --build "$build" "$@"
echo BUILD OK
