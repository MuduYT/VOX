@echo off
call "%~dp0setup_vs_env.bat"
if errorlevel 1 exit /b 1
if not exist "%~dp0build\build.ninja" (
    "%CMAKE_EXE%" -B "%~dp0build" -G Ninja -DCMAKE_MAKE_PROGRAM="%NINJA_EXE%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_DEFAULT_CMP0141=NEW -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded
    if errorlevel 1 exit /b 1
)
"%CMAKE_EXE%" --build "%~dp0build" --config Release
if errorlevel 1 exit /b 1
if defined CTEST_EXE (
    "%CTEST_EXE%" --test-dir "%~dp0build" -C Release --output-on-failure
)
