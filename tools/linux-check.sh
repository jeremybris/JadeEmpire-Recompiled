#!/bin/bash
# Development aid: compiles single sources of the port for Linux without linking, with the flags of the CMake build.
# Usage (inside Linux/WSL):  tools/linux-check.sh <build dir> <source relative to jade/> ...
# A source the build does not list yet (a new file) is compiled with the flags of its neighbours.
B="$1"; shift
SRC="$(cd "$(dirname "$0")/../jade" && pwd)"
python3 - "$B" "$SRC" "$@" <<'PY'
import json, shlex, subprocess, sys, os
b, src, files = sys.argv[1], sys.argv[2], sys.argv[3:]
cmds = {os.path.normpath(e['file']): e for e in json.load(open(os.path.join(b, 'compile_commands.json')))}
def flags_of(path):
    e = cmds.get(path)
    if not e:
        like = 'sdk/runtime/kernel/objects.cpp' if '/sdk/' in path else 'src/common/game_info.cpp'
        e = cmds[os.path.normpath(os.path.join(src, like))]
    a = shlex.split(e['command'])
    out, skip = [], False
    for i, x in enumerate(a):
        if skip: skip = False; continue
        if x in ('-o', '-MF', '-MT'): skip = True; continue
        if x in ('-c', '-MD') or x == a[-1]: continue
        out.append(x)
    return out, e['directory']
bad = 0
for f in files:
    path = os.path.normpath(os.path.join(src, f))
    a, d = flags_of(path)
    r = subprocess.run(a + ['-fsyntax-only', '-ferror-limit=40', path], cwd=d)
    print(('ok     ' if r.returncode == 0 else 'FAILED ') + f, flush=True)
    bad += r.returncode != 0
sys.exit(1 if bad else 0)
PY
