@echo off
REM ============================================================================
REM MolForge — Windows Build and Packaging Script
REM Builds MolForge for Windows 10/11 using MSVC / MinGW and Qt 6
REM ============================================================================

setlocal enabledelayedexpansion

echo ========================================================
echo   MolForge — Chemical Drawing Studio Windows Builder
echo ========================================================

REM 1. Set build directory
set BUILD_DIR=build_win
if not exist %BUILD_DIR% mkdir %BUILD_DIR%

REM 2. Configure CMake with Qt 6 and RDKit
echo Configuring CMake...
cmake -B %BUILD_DIR% ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DMOLFORGE_WITH_RDKIT=ON

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed.
    exit /b %ERRORLEVEL%
)

REM 3. Compile
echo Compiling MolForge...
cmake --build %BUILD_DIR% --config Release -j%NUMBER_OF_PROCESSORS%

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Compilation failed.
    exit /b %ERRORLEVEL%
)

REM 4. Run automated test suite
echo Running Chemical Test Suite...
ctest --test-dir %BUILD_DIR% -C Release --output-on-failure

REM 5. Deploy Qt runtime dependencies using windeployqt
echo Deploying Qt DLLs...
set QT_BIN_DIR=""
where windeployqt >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    windeployqt --release %BUILD_DIR%\bin\MolForge.exe
) else (
    echo [NOTE] windeployqt not in PATH, please ensure Qt runtime DLLs are packaged.
)

REM 6. Create NSIS installer or ZIP bundle
echo Packaging release installer...
cd %BUILD_DIR%
cpack -C Release
cd ..

echo ========================================================
echo   MolForge Windows Build and Packaging Completed!
echo ========================================================
