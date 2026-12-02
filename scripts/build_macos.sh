#!/usr/bin/env bash
set -euo pipefail

echo "========================================================"
echo "  MolForge — Chemical Drawing Studio macOS Builder"
echo "========================================================"

BUILD_DIR="build"
DIST_DIR="dist"

mkdir -p "${BUILD_DIR}" "${DIST_DIR}"

echo "1. Configuring CMake..."
cmake -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DMOLFORGE_WITH_RDKIT=ON

echo "2. Building MolForge and test suite..."
cmake --build "${BUILD_DIR}" -j"$(sysctl -n hw.ncpu)"

echo "3. Running automated chemistry test suite..."
ctest --test-dir "${BUILD_DIR}" --output-on-failure

echo "4. Packaging macOS Application DMG..."
MACDEPLOYQT="$(xcrun --find macdeployqt 2>/dev/null || command -v macdeployqt)"
"${MACDEPLOYQT}" "${BUILD_DIR}/MolForge.app"
hdiutil create -volname "MolForge" -srcfolder "${BUILD_DIR}/MolForge.app" \
    -ov -format UDZO "${DIST_DIR}/MolForge-1.0.0-macOS.dmg"

echo "========================================================"
echo "  MolForge macOS Build and Packaging Complete!"
echo "  DMG location: ${DIST_DIR}/MolForge-1.0.0-macOS.dmg"
echo "========================================================"
