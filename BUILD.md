# Build KINETIKA 2.36

The shared source is in `src/`. The Windows port and its dependencies are in `windows/`. Run commands from the repository root.

## macOS 15.1 or later

Install the Xcode Command Line Tools, Python 3, CMake, and Ninja. The Universal libraries are included in `libs/`. To use them directly, start with the `cmake -S .` command below and omit the `-DKINETIKA_LIBRARY_DIR` option. To rebuild the dependencies, run the full sequence. Graphical tests need an active desktop session.

```sh
cmake -S macos/dependencies -B build/deps -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DKINETIKA_VENDOR="$PWD/windows/vendor" -DCMAKE_OSX_DEPLOYMENT_TARGET=15.1 \
  -DCMAKE_OSX_ARCHITECTURES='arm64;x86_64'
cmake --build build/deps --target BulletDynamics BulletCollision LinearMath raylib --parallel 4
cmake -S . -B build/game -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DKINETIKA_LIBRARY_DIR="$PWD/build/deps/lib" -DCMAKE_OSX_DEPLOYMENT_TARGET=15.1 \
  -DCMAKE_OSX_ARCHITECTURES='arm64;x86_64'
cmake --build build/game --parallel 4
mkdir -p build/test-home
HOME="$PWD/build/test-home" ctest --test-dir build/game --output-on-failure --parallel 4
open build/game/Kinetika.app
```

To check the KPL parameter controls, group placement, water physics and fleet separately, run the focused tests.

```sh
HOME="$PWD/build/test-home" ctest --test-dir build/game --output-on-failure -R '^(KplPatterns|ForgeWater|ForgeFleet)$'
```

Run `bash checks/forge-fleet.sh "$PWD/build/fleet"` with a fresh output directory to test the built-in collection. [LAB.md](LAB.md) describes the earlier physics lab formats and experiments.

## Windows x64

Install CMake, Ninja, and a C++20-compatible MinGW-w64 compiler. Run these commands in a shell with that compiler on the path.

```powershell
cmake -S windows -B windows/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build windows/build --parallel 4
ctest --test-dir windows/build --output-on-failure --parallel 4
.\windows\build\Kinetika.exe
```

The build copies `assets` and `licenses` next to the executable. Launch the game with those files in place. The published Windows release uses OpenGL 3.3 and includes instructions for VirtualBox.

## Cross-compile the Windows package on macOS

Install Bash, patch, and MinGW-w64. Put `x86_64-w64-mingw32-g++` on your path or set `MINGW_CXX` to the compiler path.

```sh
out=$(mktemp -d)
bash windows/build.sh "$out/win"
echo "$out/win"
```

The script applies [the Windows patch](windows/windows-port.patch) to a copy of `src/` and links against the bundled Windows libraries. Transfer `Kinetika-2.36-Windows-x64` and the adjacent `tests` folder to Windows. From their parent directory, run `tests\check.cmd report-236` in Command Prompt. Use a fresh report directory for each run. The script runs 20 checks, including the KPL tests and reference experiments.
