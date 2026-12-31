#!/bin/bash
# Build the same Physics and Forge headers as the game without opening user data.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd -P)
out=${1:-forge-check}
mkdir "$out"
out=$(cd "$out" && pwd -P)
cd "$root"
flags=(-std=c++20 -O2 -mmacosx-version-min=15.1 -I"$root/libs/include")
for layer in core workshop systems physics game; do flags+=(-I"$root/src/$layer"); done
xcrun clang++ "${flags[@]}" src/tests/forge_fleet.cpp -Llibs -lBulletDynamics -lBulletCollision -lLinearMath -o "$out/ForgeFleet"
"$out/ForgeFleet" --write "$out/forge"
mkdir "$out/assets"
mv "$out/forge" "$out/assets/"
cd "$out"
./ForgeFleet
