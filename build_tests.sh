#!/usr/bin/env bash
# Usage : ./build_test.sh [--clean] [--sanitize] [--debug] [--with-client]
set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR=build
BUILD_TYPE=Release
SANITIZERS=OFF
BUILD_CLIENT=OFF   # les tests n'ont pas besoin de SFML

for arg in "$@"; do
    case "$arg" in
        --clean)       rm -rf "$BUILD_DIR" ;;
        --sanitize)    SANITIZERS=ON; BUILD_TYPE=Debug ;;
        --debug)       BUILD_TYPE=Debug ;;
        --with-client) BUILD_CLIENT=ON ;;
        *) echo "Option inconnue : $arg" >&2; exit 2 ;;
    esac
done

command -v conan >/dev/null || { echo "conan n'est pas installé (pip install conan)" >&2; exit 1; }

# Crée le profil Conan par défaut s'il n'existe pas encore
conan profile path default >/dev/null 2>&1 || conan profile detect

# 1. Dépendances (asio, nlohmann_json, SFML...) + génération des fichiers CMake
conan install . \
    --output-folder="$BUILD_DIR" \
    --build=missing \
    -s build_type="$BUILD_TYPE" \
    -s compiler.cppstd=20

# 2. Localise le toolchain généré (son emplacement dépend du layout de conanfile.txt)
TOOLCHAIN=$(find "$BUILD_DIR" -name conan_toolchain.cmake | head -n 1)
[ -n "$TOOLCHAIN" ] || { echo "conan_toolchain.cmake introuvable" >&2; exit 1; }

# 3. Configure, compile, teste
cmake -B "$BUILD_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DBUILD_TESTS=ON \
    -DBUILD_CLIENT="$BUILD_CLIENT" \
    -DSANITIZERS="$SANITIZERS"

cmake --build "$BUILD_DIR" -j"$(nproc)"

ctest --test-dir "$BUILD_DIR" --output-on-failure