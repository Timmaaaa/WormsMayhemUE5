@echo off
set ENGINE_DIR=D:\Epic Games\UE_5.8\UE_5.8
set PROJECT_DIR=%~dp0
set PROJECT_FILE=%PROJECT_DIR%WormsMayhem.uproject
set UAT=%ENGINE_DIR%\Engine\Build\BatchFiles\RunUAT.bat
set BUILD_DIR=%PROJECT_DIR%Build

if not exist "%UAT%" (
    echo ERROR: RunUAT.bat not found at %UAT%
    exit /b 1
)

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

echo === Staging Mods ===
if exist "%BUILD_DIR%\Mods" rmdir /s /q "%BUILD_DIR%\Mods"
mkdir "%BUILD_DIR%\Mods"
xcopy /s /e /i /y "%PROJECT_DIR%Mods\*" "%BUILD_DIR%\Mods\"

echo === Cooking Content ===
call "%UAT%" BuildCookRun ^
    -project="%PROJECT_FILE%" ^
    -noP4 ^
    -clientconfig=Development ^
    -build ^
    -cook ^
    -stage ^
    -archive ^
    -archivedirectory="%BUILD_DIR%\Win64Release" ^
    -pak ^
    -iostore ^
    -utf8output ^
    -compressed

if %ERRORLEVEL% neq 0 (
    echo ERROR: BuildCookRun failed with code %ERRORLEVEL%
    exit /b %ERRORLEVEL%
)

echo === Copying Mods to packaged build ===
if exist "%BUILD_DIR%\Win64Release\WormsMayhem\Mods" rmdir /s /q "%BUILD_DIR%\Win64Release\WormsMayhem\Mods"
mkdir "%BUILD_DIR%\Win64Release\WormsMayhem\Mods"
xcopy /s /e /i /y "%BUILD_DIR%\Mods\*" "%BUILD_DIR%\Win64Release\WormsMayhem\Mods\"

echo === Done ===
echo Package ready at: %BUILD_DIR%\Win64Release\WormsMayhem\