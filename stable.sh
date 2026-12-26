#!/bin/bash
# Keep each accepted release under a distinct version. Existing releases
# are immutable here. A new snapshot requires a new CMake version.
set -euo pipefail
cd "$(dirname "$0")"
build="${1:-build}"
releases="${2:-releases}"
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" -j 4
ctest --test-dir "$build" -j 4 --output-on-failure
version="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$build/Kinetika.app/Contents/Info.plist")"
mkdir -p "$releases"
name="Kinetika $version.app"
dest="$releases/$version"
if [[ -e "$dest" ]]; then echo "Already archived: $dest" >&2; exit 1;fi
stage="$(mktemp -d "$releases/.candidate-XXXXXX")"
ditto --noextattr --norsrc "$build/Kinetika.app" "$stage/$name"
codesign --verify --deep --strict "$stage/$name"
diff -qr src "$stage/$name/Contents/Resources/source/src"
diff -qr assets "$stage/$name/Contents/Resources/assets"
diff -qr licenses "$stage/$name/Contents/Resources/licenses"
ditto -c -k --noextattr --norsrc --keepParent "$stage/$name" "$stage/Kinetika-$version-Mac.zip"
mkdir "$stage/Workshop-$version"
for file in src assets libs licenses *.blend *.icns CMakeLists.txt README.md LAB.md stable.sh generate_vehicles.py;do
 ditto --noextattr --norsrc "$file" "$stage/Workshop-$version/$file"
done
cp "$build/Testing/Temporary/LastTest.log" "$stage/tests.log"
cp "$build/sanity/reference.csv" "$stage/reference.csv"
(cd "$stage" && shasum -a 256 ./*.zip > SHA256SUMS)
mkdir "$dest"
mv "$stage"/* "$dest/"
rmdir "$stage"
echo "$dest"

