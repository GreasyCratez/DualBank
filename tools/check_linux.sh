#!/usr/bin/env bash
# DualBank 2: the extra checks that need Linux (or WSL), on top of python tools/build_all.py.
#
#   tools/check_linux.sh        DSP tests under ASan/UBSan, native .so of both plugins, arm32 libc-import check,
#                               end-to-end sidechain test with the two real libraries side by side
#
# Run tools/build_all.py first (it makes the arm32 builds this inspects). Needs g++, readelf and python3; zig from the
# SDK, from $ZIG, or ~/mftools/zigpkg/ziglang/zig. The SDK is two folders up (<sdk>/plugins/DualBank 2) or $MPC_SDK.
set -euo pipefail
PROJ="$(cd "$(dirname "$0")/.." && pwd)"
SDK="${MPC_SDK:-$(cd "$PROJ/../.." && pwd)}"
SC="$PROJ/DualBank SC Send"
cd "$PROJ"
ZIG="${ZIG:-$(command -v zig || echo "$HOME/mftools/zigpkg/ziglang/zig")}"
[ -n "${PYLIB:-}" ] && export PYTHONPATH="$PYLIB${PYTHONPATH:+:$PYTHONPATH}"
[ -d "$HOME/mftools/pylib" ] && export PYTHONPATH="$HOME/mftools/pylib${PYTHONPATH:+:$PYTHONPATH}"
ZIGARG=(); [ -x "$ZIG" ] && ZIGARG=(--zig "$ZIG")
[ -f "$SDK/tools/build.py" ] || { echo "No MPC Plugin SDK at $SDK (set MPC_SDK)"; exit 1; }

echo "== DSP tests (engine + sidechain bus, ASan/UBSan)"
mkdir -p build/linux
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Wshadow -Werror \
    -Isrc tests/dsp_test.cpp -o build/linux/dsp_test_asan
./build/linux/dsp_test_asan > build/linux/dsp_test_asan.log || { cat build/linux/dsp_test_asan.log; exit 1; }
echo "ok"

echo "== arm32 imports that pass structs to libc (the DualBank fstat lesson)"
for p in "$PROJ:dualbank-2" "$SC:dualbank-sc-send"; do
  dir="${p%:*}"; slug="${p##*:}"
  ARM32=$(find "$dir/build" -name "$slug-arm32.so" | head -1)
  [ -n "$ARM32" ] || { echo "no arm32 build of $slug: run python tools/build_all.py first"; exit 1; }
  if readelf --dyn-syms "$ARM32" | grep -E ' (fstat|stat|lstat|__fxstat|__xstat)' ; then
    echo "WARNING: struct-passing libc call in the $slug arm32 build"; else echo "$slug: none"; fi
done

echo "== native Linux .so of both plugins"
(cd "$SDK" && python3 tools/build.py "$PROJ" --target native "${ZIGARG[@]}" >/dev/null)
(cd "$SDK" && python3 tools/build.py "$SC" --target native "${ZIGARG[@]}" >/dev/null)

echo "== end-to-end sidechain: the two real libraries side by side, both processing orders"
g++ -std=c++17 -O2 -Wall -I"$SDK/framework" tests/sc_e2e.cpp -ldl -o build/linux/sc_e2e
./build/linux/sc_e2e "$PROJ/build/native/dualbank-2.so" "$SC/build/native/dualbank-sc-send.so"
echo "== all Linux checks passed"
