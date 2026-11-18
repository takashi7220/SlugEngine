@echo off
setlocal
pushd "%~dp0"

if not defined SLUG_INITIALIZED_ENVIRONMENT (
     call %~dp0../../../../SetupEnvironment.bat
)

set PROJECT_PATH=%~dp0GeneratorApp\SlugCodeGenerator.csproj
echo %SLUG_MSBUILD_PATH% %PROJECT_PATH%
%SLUG_MSBUILD_PATH% %PROJECT_PATH% /restore /t:Build /p:Configuration=Release

set SRC_DIR=%~dp0/GeneratorApp/bin/Release/net10.0/
set DST_DIR=%SLUG_ENGINE_TOOLS_BIN_PATH%/SlugCodeGenerator/

if exist "%DST_DIR%/" rmdir /s /q "%DST_DIR%"
mkdir "%DST_DIR%"
robocopy %SRC_DIR% %DST_DIR% /E

popd
endlocal