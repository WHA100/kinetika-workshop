@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "game=%~dp0..\@GAME@"
if not exist "%game%\Kinetika.exe" (
 echo Expected game at "%game%\Kinetika.exe".
 exit /b 2
)
set "out=%TEMP%\KinetikaCheck-%RANDOM%-%RANDOM%"
if not "%~1"=="" set "out=%~f1"
mkdir "%out%" || exit /b 2
mkdir "%out%\profile" || exit /b 2
set "LOCALAPPDATA=%out%\profile"
set "TEMP=%LOCALAPPDATA%"
set "TMP=%LOCALAPPDATA%"
pushd "%out%" || exit /b 2
set /a failed=0,passed=0 >nul
pushd "%game%" || exit /b 2
call :run ForgeFleet
call :run KplPatterns
popd
for %%t in (mirrorAndBalance customCompoundPhysics generatedProfilePhysics hollowProfilePhysics proceduralWorkshop temperatureDiagnostics editor haul shared debris mass) do call :run InteractionTests %%t
call :run ThermalTests
call :run TransportTests
call :run PhysicsTests ForgePhysics
call :run PhysicsTests ForgeWater
call :run PhysicsTests FragmentContacts
call :run PhysicsTests
echo START Kinetika.exe --reference
"%game%\Kinetika.exe" --reference reference
call :record %errorlevel%
echo PASS %passed%  FAIL %failed%
echo Results in "%out%"
popd
if not "%failed%"=="0" exit /b 1
exit /b 0

:run
echo START %*
"%~dp0%~1.exe" %2
call :record %errorlevel%
exit /b

:record
echo EXIT %1
if "%1"=="0" (set /a passed+=1 >nul) else (set /a failed+=1 >nul)
exit /b
