@echo off
setlocal enabledelayedexpansion

set "VS_PATH="
if exist "F:\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VS_PATH=F:\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" (
    set "VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" (
    set "VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
)

if defined VS_PATH (
    echo [OpenMat] Initializing MSVC environment via %VS_PATH%...
    call "%VS_PATH%"
) else (
    echo [OpenMat] Warning: vcvars64.bat not found in default locations. Assuming environment is already initialized.
)

set BUILD_DIR=%~dp0..\build\ninja-release
set CONFIG=Release
set CUDA_FLAG=OFF

if "%1"=="--cuda" (
    set CUDA_FLAG=ON
    echo [OpenMat] CUDA backend requested.
)

echo [OpenMat] Configuring CMake into %BUILD_DIR%...
cmake -S "%~dp0.." -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%CONFIG% -DOPENMAT_CUDA=%CUDA_FLAG% -DOPENMAT_BUILD_IDE=ON -DOPENMAT_BUILD_TESTS=ON

if %ERRORLEVEL% neq 0 (
    echo [OpenMat] CMake configuration failed!
    exit /b %ERRORLEVEL%
)

echo [OpenMat] Building targets...
cmake --build "%BUILD_DIR%" --config %CONFIG%

if %ERRORLEVEL% neq 0 (
    echo [OpenMat] Build failed!
    exit /b %ERRORLEVEL%
)

echo [OpenMat] Running test suite...
ctest --test-dir "%BUILD_DIR%" --output-on-failure -C %CONFIG%

echo [OpenMat] Build and test complete!
