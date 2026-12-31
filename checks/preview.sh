#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd -P)
out=${1:-preview-check}
mkdir "$out"
cd "$out"
export HOME="$PWD"
ln -s "$root/assets" assets
cp "$root/checks/compound-232.kin" .
flags=(-std=c++20 -O1 -mmacosx-version-min=15.1 -I"$root/libs/include")
for layer in core workshop systems physics game; do
 flags+=(-I"$root/src/$layer")
done
for target in live-preview panel composite-edits mirror-stress; do
 xcrun clang++ "${flags[@]}" "$root/checks/$target.cpp" -L"$root/libs" -lraylib \
   -lBulletDynamics -lBulletCollision -lLinearMath -lz -framework Cocoa -framework IOKit \
   -framework CoreVideo -framework OpenGL -o "$target"
done
./live-preview "$PWD" "$PWD" small
./live-preview "$PWD" "$PWD" normal
./panel
./composite-edits
./mirror-stress
