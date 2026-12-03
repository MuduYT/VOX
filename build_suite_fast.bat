@echo off
call "%~dp0setup_vs_env.bat"
if errorlevel 1 exit /b 1
"%CMAKE_EXE%" --build "%~dp0build" --config Release --target VoxCraftApexSuite_VST3 VoxCraftApexSuite_Standalone ApexSuiteTests
