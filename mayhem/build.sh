#!/usr/bin/env bash
# mayhem/build.sh — openFrameworks: sanitized fuzz harnesses + upstream unit tests.
# Re-runnable and offline: the prebuilt apothecary libraries come from the
# in-image tarball ($OF_LIBS_TARBALL), unpacked into libs/ (gitignored upstream).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${OF_LIBS_TARBALL:=/opt/toolchains/deps/oflibs-v12.2.0/openFrameworksLibs_linux_64_gcc10.tar.bz2}"
export CC CXX
cd "$SRC"

# 0) the prebuilt third-party libs (what scripts/linux/download_libs.sh would fetch)
tar -xjf "$OF_LIBS_TARBALL" -C libs

OUT="$SRC/mayhem/out"
mkdir -p "$OUT"

# 1) fuzz build: core + addons + harnesses, all with the sanitizer flags
# UBSan float-cast-overflow is relaxed: ofColor_<int>'s float constructor
# (types/ofColor.cpp:174) converts 2^31 out of range in a static initializer at
# startup, so it fires before any input. ASan and the rest of UBSan stay halting.
UBSAN_RELAX=""
case "$SANITIZER_FLAGS" in *undefined*) UBSAN_RELAX="-fno-sanitize=float-cast-overflow" ;; esac
FUZZ_FLAGS="$SANITIZER_FLAGS $UBSAN_RELAX -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
$CC $SANITIZER_FLAGS $UBSAN_RELAX $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/lsan_off.o"
# Debug config (as upstream's CI tests): OFCore.cmake defines NDEBUG for every
# non-Debug config, which would compile out the asserts in the fuzzed parsers
# (tinyxml, oscpack). -O1 replaces CMake's Debug default of -g -O0.
cmake -S mayhem/fuzz -B mayhem/build-fuzz -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DOF_BUILD_CORE=ON -DOF_USE_CCACHE=OFF \
  -DCMAKE_C_FLAGS="$FUZZ_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
  -DCMAKE_C_FLAGS_DEBUG="-O1" -DCMAKE_CXX_FLAGS_DEBUG="-O1" \
  -DFUZZ_OUT="$OUT" -DLIB_FUZZING_ENGINE="$LIB_FUZZING_ENGINE" \
  -DSTANDALONE_MAIN_OBJ="$OUT/standalone_main.o" -DLSAN_OFF_OBJ="$OUT/lsan_off.o"
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS"

# 2) upstream's unit tests, exactly as upstream's CI builds them (of.yml "Tests
# (ctest)"): the core CMake project with -DOF_BUILD_TESTS=ON registers every
# tests/<group>/<project> for this platform with CTest. NORMAL flags (no
# sanitizers); the binaries land in tests/<group>/<project>/bin (gitignored).
cmake -S libs/openFrameworksCompiled/project/CMake -B mayhem/build-tests -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DOF_BUILD_TESTS=ON -DOF_USE_CCACHE=OFF \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build-tests -j"$MAYHEM_JOBS"
