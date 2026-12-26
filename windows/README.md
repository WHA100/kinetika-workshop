# Исходники KINETIKA для Windows x64

Для нативной сборки используйте CMake, Ninja и MinGW-w64 с поддержкой C++20. Из каталога `windows` выполните команды в терминале с доступным компилятором.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure --parallel 4
.\build\Kinetika.exe
```

Для кросс-сборки на macOS установите MinGW-w64 и передайте файл инструментов.

```sh
cmake -S . -B build-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/mingw-x64.cmake"
cmake --build build-x64 --parallel 4
```

Для запуска оставьте ресурсный каталог `assets` рядом с `Kinetika.exe`. CMake копирует ресурсы и лицензии после сборки. Сохранения Windows находятся в `%LOCALAPPDATA%\Kinetika`. Для записи лабораторного видео нужен FFmpeg с libx264 в PATH.
