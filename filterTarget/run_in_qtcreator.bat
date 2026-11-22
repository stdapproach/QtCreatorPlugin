@echo off
setlocal EnableExtensions

rem ============================================================================
rem  Starts Qt Creator with the TargetFilter plugin and a separate settings
rem  folder (your normal Qt Creator profile stays untouched).
rem
rem  Edit the three settings below, or set the variables in the environment
rem  before running (an already set variable wins):
rem    set QTC_EXE=D:\Qt\Tools\QtCreator\bin\qtcreator.exe
rem    set PLUGIN_DIR=D:\build\target_filter\lib\qtcreator\plugins
rem ============================================================================

rem 1. Path to qtcreator.exe
if not defined QTC_EXE set "QTC_EXE=C:\Qt\Tools\Qt Creator 21.0.0-rc1\bin\qtcreator.exe"

rem 2. Folder that contains TargetFilter.dll (lib\qtcreator\plugins of the build folder).
rem    Leave empty to search "build" next to this script (Debug builds are skipped,
rem    a Debug plugin cannot be loaded by a release Qt Creator).
if not defined PLUGIN_DIR set "PLUGIN_DIR="

rem 3. Settings folder of this test profile
if not defined SETTINGS_DIR set "SETTINGS_DIR=%TEMP%\qtc-dev-targetfilter"

rem ---------------------------------------------------------------------------
if not defined PLUGIN_DIR (
  for /f "delims=" %%F in ('dir /s /b "%~dp0build\TargetFilter.dll" 2^>nul ^| findstr /v /i "Debug"') do set "PLUGIN_DIR=%%~dpF"
)
if defined PLUGIN_DIR if "%PLUGIN_DIR:~-1%"=="\" set "PLUGIN_DIR=%PLUGIN_DIR:~0,-1%"

if not exist "%QTC_EXE%" (
  echo Qt Creator not found: "%QTC_EXE%"
  echo Edit QTC_EXE in this file or set the QTC_EXE environment variable.
  pause
  exit /b 1
)
if not defined PLUGIN_DIR (
  echo TargetFilter.dll not found in "%~dp0build" ^(Debug builds are skipped^).
  echo Build the plugin in RelWithDebInfo or Release, or set PLUGIN_DIR in this file.
  pause
  exit /b 1
)
if not exist "%PLUGIN_DIR%\TargetFilter.dll" (
  echo TargetFilter.dll not found in "%PLUGIN_DIR%"
  pause
  exit /b 1
)

echo Qt Creator : %QTC_EXE%
echo Plugin dir : %PLUGIN_DIR%
echo Settings   : %SETTINGS_DIR%
start "" "%QTC_EXE%" -pluginpath "%PLUGIN_DIR%" -settingspath "%SETTINGS_DIR%"
endlocal
