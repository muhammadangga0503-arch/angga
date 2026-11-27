@echo off
rem ===========================================================================
rem  ONE MIX HERITAGE V3 - Generate a Visual Studio (MSVC) solution
rem  Default UI = native-lite (good for 2 GB RAM).
rem  WebView2 UI like ONE_MIX_PRO:  set OMH_WEBVIEW=ON  before running.
rem  Optional ASIO:  set ASIO_SDK_DIR=C:\path\asiosdk
rem ===========================================================================
setlocal

where cmake >nul 2>nul
if errorlevel 1 ( echo [ERROR] CMake not found. https://cmake.org/download/ & pause & exit /b 1 )

set UIARG=-DOMH_WEBVIEW=OFF
if /I "%OMH_WEBVIEW%"=="ON" set UIARG=-DOMH_WEBVIEW=ON

set ASIO_ARG=
if not "%ASIO_SDK_DIR%"=="" set ASIO_ARG=-DASIO_SDK_DIR=%ASIO_SDK_DIR%

echo Generating Visual Studio 2022 solution (%UIARG%)...
cmake -B build -G "Visual Studio 17 2022" -A x64 %UIARG% %ASIO_ARG%
if errorlevel 1 ( echo [ERROR] CMake generate failed. & pause & exit /b 1 )

if /I "%OMH_WEBVIEW%"=="ON" (
    set "JUCE_JS=build\_deps\juce-src\modules\juce_gui_extra\native\javascript\index.js"
    if exist "%JUCE_JS%" (
        if not exist "WebUI\juce" mkdir "WebUI\juce"
        if not exist "WebUI\juce\index.js" (
            copy /Y "%JUCE_JS%" "WebUI\juce\index.js" >nul
            cmake -B build -G "Visual Studio 17 2022" -A x64 %UIARG% %ASIO_ARG%
        )
    )
)

echo [OK] Solution: build\OneMixHeritageEngine.sln  (config Release)
start "" "build\OneMixHeritageEngine.sln"
endlocal
