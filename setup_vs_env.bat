@echo off
REM Auto-discovers MSVC (vcvars64.bat), CMake, CTest & Ninja across any Visual Studio
REM installation (VS 2022 / VS 2026 / BuildTools / Community / Pro / Enterprise) or PATH.

set "VS_INSTALL_DIR="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VS_INSTALL_DIR=%%i"
    )
)

if not defined VS_INSTALL_DIR (
    for %%p in (
        "C:\Program Files\Microsoft Visual Studio\18\Community"
        "C:\Program Files\Microsoft Visual Studio\18\Professional"
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise"
        "C:\Program Files\Microsoft Visual Studio\18\BuildTools"
        "C:\Program Files\Microsoft Visual Studio\2022\Community"
        "C:\Program Files\Microsoft Visual Studio\2022\Professional"
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
        "C:\Program Files\Microsoft Visual Studio\2022\BuildTools"
    ) do (
        if not defined VS_INSTALL_DIR if exist "%%~p\VC\Auxiliary\Build\vcvars64.bat" set "VS_INSTALL_DIR=%%~p"
    )
)

where cl.exe >nul 2>&1
if errorlevel 1 (
    if not defined VS_INSTALL_DIR (
        echo [ERROR] Could not locate Visual Studio C++ x64 build tools via vswhere or standard paths.
        exit /b 1
    )
    call "%VS_INSTALL_DIR%\VC\Auxiliary\Build\vcvars64.bat"
    if errorlevel 1 exit /b 1
)

set "_CL_=/Z7"

set "CMAKE_EXE="
where cmake.exe >nul 2>&1 && set "CMAKE_EXE=cmake.exe"
if not defined CMAKE_EXE if defined VS_INSTALL_DIR if exist "%VS_INSTALL_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=%VS_INSTALL_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
)
if not defined CMAKE_EXE (
    echo [ERROR] cmake.exe not found in PATH or Visual Studio CommonExtensions.
    exit /b 1
)

set "CTEST_EXE="
where ctest.exe >nul 2>&1 && set "CTEST_EXE=ctest.exe"
if not defined CTEST_EXE if defined VS_INSTALL_DIR if exist "%VS_INSTALL_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe" (
    set "CTEST_EXE=%VS_INSTALL_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"
)

set "NINJA_EXE="
where ninja.exe >nul 2>&1 && set "NINJA_EXE=ninja.exe"
if not defined NINJA_EXE if defined VS_INSTALL_DIR if exist "%VS_INSTALL_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" (
    set "NINJA_EXE=%VS_INSTALL_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
)
if not defined NINJA_EXE (
    echo [ERROR] ninja.exe not found in PATH or Visual Studio CommonExtensions.
    exit /b 1
)

exit /b 0
