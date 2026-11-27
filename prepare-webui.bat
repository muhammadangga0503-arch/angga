@echo off
rem ===========================================================================
rem  Copy JUCE's frontend helper (window.__JUCE__ bridge) into WebUI\juce\.
rem  Run AFTER the first configure (generate-msvc.bat / build-windows.bat),
rem  because JUCE is fetched during configure.
rem ===========================================================================
setlocal
set "SRC=build\_deps\juce-src\modules\juce_gui_extra\native\javascript\index.js"

if not exist "%SRC%" (
    echo [ERROR] Not found: %SRC%
    echo         Run generate-msvc.bat first ^(it downloads JUCE^), then re-run this.
    pause
    exit /b 1
)

if not exist "WebUI\juce" mkdir "WebUI\juce"
copy /Y "%SRC%" "WebUI\juce\index.js" >nul
echo [OK] Copied JUCE frontend helper -> WebUI\juce\index.js
echo      Re-run generate-msvc.bat (or rebuild) so it gets embedded in the .exe.
pause
