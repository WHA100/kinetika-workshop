# Build KINETIKA 2.26

The workshop source is at the repository root. The Windows port and its dependency sources are in `windows/`.

## macOS 15.1 or later

Install the Xcode Command Line Tools, CMake, and Ninja. From the repository root, build the static dependencies and the Universal app.

```sh
cmake -S macos/dependencies -B build/deps -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DKINETIKA_VENDOR="$PWD/windows/vendor" -DCMAKE_OSX_DEPLOYMENT_TARGET=15.1 \
  -DCMAKE_OSX_ARCHITECTURES='arm64;x86_64'
cmake --build build/deps --target BulletDynamics BulletCollision LinearMath raylib --parallel 4
cmake -S . -B build/game -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DKINETIKA_LIBRARY_DIR="$PWD/build/deps/lib" -DCMAKE_OSX_DEPLOYMENT_TARGET=15.1 \
  -DCMAKE_OSX_ARCHITECTURES='arm64;x86_64'
cmake --build build/game --parallel 4
ctest --test-dir build/game --output-on-failure --parallel 4
open build/game/Kinetika.app
```

See [LAB.md](LAB.md) for the physics lab formats and experiments.

## Windows x64

Install CMake, Ninja, and a C++20-compatible MinGW-w64 compiler. Run these commands in a shell with that compiler on the path.

```powershell
cmake -S windows -B windows/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build windows/build --parallel 4
ctest --test-dir windows/build --output-on-failure --parallel 4
.\windows\build\Kinetika.exe
```

The build copies `assets` and `licenses` next to the executable. Launch the game with those files in place. The published Windows release uses OpenGL 3.3 and includes instructions for VirtualBox.
