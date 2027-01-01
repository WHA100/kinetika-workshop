#!/bin/bash
# Cross-compile the Windows x64 game and test programs on macOS.
set -euo pipefail
windows=$(cd "$(dirname "$0")" && pwd -P)
root=$(dirname "$windows")
out=${1:-build-windows}
version=$(sed -nE 's/^project\(Kinetika VERSION ([0-9.]+) .*/\1/p' "$root/CMakeLists.txt")
test -n "$version" || { echo "Missing game version in CMakeLists.txt" >&2; exit 1; }
game="Kinetika-$version-Windows-x64"
compiler=${MINGW_CXX:-x86_64-w64-mingw32-g++}
command -v "$compiler" >/dev/null || { echo "Missing MinGW-w64 compiler: $compiler" >&2; exit 1; }
mkdir "$out" || { echo "Please specify a new build directory." >&2; exit 1; }
out=$(cd "$out" && pwd -P)
export COPYFILE_DISABLE=1
cp -R "$root/src" "$out/"
cd "$out"
patch -p1 -F0 < "$windows/windows-port.patch"
mkdir tests
sed "s/@GAME@/$game/g" "$windows/check.cmd" > tests/check.cmd
cp -R "$windows/portable" "$game"
cp -R "$root/assets" "$game/"
flags=(
 -std=gnu++20 -O3 -DNDEBUG -DGRAPHICS_API_OPENGL_33 -DPLATFORM_DESKTOP
 -Isrc/core -Isrc/workshop -Isrc/systems -Isrc/physics -Isrc/game
 -I"$root/libs/include" -I"$windows/zlib" -static -static-libgcc -static-libstdc++
 -Wl,--no-insert-timestamp
)
libs=(
 -L"$windows/lib" -lraylib -lopengl32 -lglu32 -lwinmm -lBulletDynamics -lBulletCollision -lLinearMath -lkinetika_zlib
 -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 -lpsapi
)
build_target() {
 local target=$1
 shift
 "$compiler" "${flags[@]}" -o "$target.exe" "$@" "${libs[@]}"
 printf 'Built %s.exe\n' "$target"
}
# Keep at most two compilers active. Wait for both even on failure.
build_target "$game/Kinetika" src/main.cpp src/windows_platform.cpp &
game_pid=$!
build_tests() {
 build_target tests/ForgeFleet src/tests/forge_fleet.cpp
 build_target tests/KplPatterns src/tests/kpl_patterns.cpp
 build_target tests/InteractionTests src/tests/interaction_tests.cpp
 build_target tests/PhysicsTests src/tests/tests.cpp
 build_target tests/ThermalTests src/tests/thermal_tests.cpp
 build_target tests/TransportTests src/tests/transport_tests.cpp
}
build_tests &
tests_pid=$!
status=0
wait "$game_pid" || status=1
wait "$tests_pid" || status=1
exit "$status"
