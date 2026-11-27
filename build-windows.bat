@echo off
rem ===========================================================================
rem  ONE MIX HERITAGE V3 - One-click Windows build -> .exe
rem  Default UI = native-lite (good for 2 GB RAM).
rem  For the WebView2 (HTML) UI like ONE_MIX_PRO:  set OMH_WEBVIEW=ON  first.
rem  Optional ASIO:  set ASIO_SDK_DIR=C:\path\asiosdk
rem ===========================================================================
setlocal

where cmake >nul 2>nul
if errorlevel 1 ( echo [ERROR] CMake not found. https://cmake.org/download/ & pause & exit /b 1 )

set UIARG=-DOMH_WEBVIEW=OFF
if /I "%OMH_WEBVIEW%"=="ON" set UIARG=-DOMH_WEBVIEW=ON

set ASIO_ARG=
if not "%ASIO_SDK_DIR%"=="" set ASIO_ARG=-DASIO_SDK_DIR=%ASIO_SDK_DIR%

echo [1/4] Configuring (%UIARG%; downloads JUCE on first run)...
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release %UIARG% %ASIO_ARG%
if errorlevel 1 ( echo [ERROR] Configure failed. & pause & exit /b 1 )

if /I "%OMH_WEBVIEW%"=="ON" (
    set "JUCE_JS=build\_deps\juce-src\modules\juce_gui_extra\native\javascript\index.js"
    if exist "%JUCE_JS%" (
        if not exist "WebUI\juce" mkdir "WebUI\juce"
        if not exist "WebUI\juce\index.js" (
            echo [2/4] Installing JUCE frontend helper (window.__JUCE__ bridge)...
            copy /Y "%JUCE_JS%" "WebUI\juce\index.js" >nul
            cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release %UIARG% %ASIO_ARG%
        )
    )
) else (
    echo [2/4] Native-lite UI - no WebView helper needed.
)

echo [3/4] Building Release...
cmake --build build --config Release
if errorlevel 1 ( echo [ERROR] Build failed. & pause & exit /b 1 )

echo [4/4] DONE. EXE: build\OneMixHeritageEngine_artefacts\Release\"ONE MIX HERITAGE V3 Engine.exe"
pause
