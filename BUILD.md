# Сборка KINETIKA 2.23

В этом репозитории хранятся исходники, модели Blender, игровые ресурсы, зависимости и лицензии. Репозиторий и выпуски доступны аккаунтам GitHub, которым предоставлен доступ.

## Windows x64

[Скачайте ZIP готовой игры](https://github.com/WHA100/kinetika-workshop/releases/download/v2.23/Kinetika-2.23-Windows-x64.zip), распакуйте в отдельную папку и запустите `Kinetika.exe`. Оставьте папку `assets` рядом с исполняемым файлом. Инструкция по запуску в VirtualBox с программным OpenGL находится в папке сборки. Исходники порта и команды компиляции находятся в [windows/](windows/README.md).

## macOS на Apple Silicon

Из корня репозитория запустите сборку на Mac с Xcode Command Line Tools, CMake и Ninja.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure --parallel 4
codesign --verify --deep --strict build/Kinetika.app
```

Полная сборка копирует ресурсы в `build/Kinetika.app` и запускает эталонные проверки механики. Лабораторные команды описаны в [LAB.md](LAB.md).
