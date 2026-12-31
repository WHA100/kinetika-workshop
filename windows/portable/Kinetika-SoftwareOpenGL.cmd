@echo off
setlocal
set "GALLIUM_DRIVER=d3d12"
set "LIBGL_ALWAYS_SOFTWARE=true"
pushd "%~dp0" || exit /b 1
if not exist opengl32.dll (
    echo Run Enable-SoftwareOpenGL.ps1 to install the application-local driver.
    popd
    exit /b 1
)
Kinetika.exe %*
set "kinetika_exit=%errorlevel%"
popd
exit /b %kinetika_exit%
