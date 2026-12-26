# Сборка KINETIKA 2.23

В этом репозитории хранятся исходники, модели Blender, игровые ресурсы, зависимости и лицензии. Репозиторий и выпуски доступны аккаунтам GitHub, которым предоставлен доступ.

## Windows x64

[Скачайте ZIP готовой игры](https://github.com/WHA100/kinetika-workshop/releases/download/v2.23/Kinetika-2.23-Windows-x64.zip), распакуйте в отдельную папку и запустите `Kinetika.exe`. Оставьте папку `assets` рядом с исполняемым файлом. Инструкция по запуску в VirtualBox с программным OpenGL находится в папке сборки. Исходники порта и команды компиляции находятся в [windows/](windows/README.md).

## macOS Universal, macOS 15.1 и новее

В готовой сборке есть срезы Apple Silicon и Intel. Чтобы получить приложение целиком, клонируйте репозиторий с аккаунта GitHub, у которого есть доступ.

```sh
gh repo clone WHA100/kinetika-workshop -- --depth 1
```

Откройте `builds/macos-universal/Kinetika 2.23 Sequoia.app`. Для сборки из исходников нужны Xcode Command Line Tools, CMake и Ninja. Команды из корня репозитория собирают Bullet и raylib для обеих архитектур под macOS 15.1.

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
codesign --verify --deep --strict build/game/Kinetika.app
```

Полная сборка копирует ресурсы в `build/game/Kinetika.app` и запускает эталонные проверки механики. Лабораторные команды описаны в [LAB.md](LAB.md).
