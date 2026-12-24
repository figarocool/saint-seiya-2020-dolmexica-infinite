#!/bin/bash
# librerie-windows.sh cartella : scarica e compila le librerie per la versione Windows (poi: make -f Makefile.windows LIBRERIE=cartella)
set -e
mkdir -p "$1/src"; P=$(realpath "$1"); cd "$P/src"
prendi() { curl -sfL "$1" | tar xz; }
prendi https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.tar.gz
prendi https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
prendi https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz
prendi https://github.com/pnggroup/libpng/archive/refs/tags/v1.6.50.tar.gz
prendi https://github.com/freetype/freetype/archive/refs/tags/VER-2-13-3.tar.gz
cat > mingw.cmake <<'F'
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc-posix)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++-posix)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
F
compila() { cmake -S "$1" -B "b-$2" -DCMAKE_TOOLCHAIN_FILE="$PWD/mingw.cmake" -DCMAKE_INSTALL_PREFIX="$P" -DCMAKE_PREFIX_PATH="$P" -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF "${@:3}"; cmake --build "b-$2" -j8 --target install; }
compila zlib-1.3.1 zlib; rm -f "$P/lib/libzlib.dll.a" "$P/bin/libzlib.dll"; mv "$P/lib/libzlibstatic.a" "$P/lib/libz.a"
compila zstd-1.5.7/build/cmake zstd -DZSTD_BUILD_PROGRAMS=OFF -DZSTD_BUILD_SHARED=OFF
compila libpng-1.6.50 png -DPNG_SHARED=OFF -DPNG_TESTS=OFF -DPNG_TOOLS=OFF -DZLIB_LIBRARY="$P/lib/libz.a" -DZLIB_INCLUDE_DIR="$P/include"
compila freetype-VER-2-13-3 ft -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_ZLIB=ON
cp -r SDL2-2.32.10/x86_64-w64-mingw32/{include,lib,bin} "$P/"
