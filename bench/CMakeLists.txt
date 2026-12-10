# Builds the benchmark program against the solver sources of any BitBully
# version, so that every version runs exactly the same benchmark code:
#
#   cmake -S bench -B <build-dir> -DCMAKE_BUILD_TYPE=Release \
#         -DBITBULLY_SRC=<src folder of the version to benchmark>
#   cmake --build <build-dir> --config Release
#
# scripts/bench_compare.py does this for you. Without BITBULLY_SRC, the src/
# folder of this checkout is used. The reference solver (Pascal Pons' solver,
# thirdParty/connect4) always comes from this checkout.
cmake_minimum_required(VERSION 3.16)

project(BitBullyBenchmark CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(BITBULLY_SRC "${REPO_ROOT}/src" CACHE PATH
    "src folder of the BitBully version to benchmark")

# Same optimization settings as the library build (CMakeLists.txt at the
# repository root and thirdParty/CMakeLists.txt). Keep them in sync.
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3")
elseif (MSVC)
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /MT")
endif ()
add_compile_definitions(NDEBUG)
if (POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif ()
if (WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif ()

# The library's own sources (the same list as cppBitBully at the root). Not
# every version has every file.
set(BITBULLY_SOURCES)
foreach (name BitBully.cpp Board.cpp TranspositionTable.cpp MoveList.cpp OpeningBook.cpp)
    if (EXISTS "${BITBULLY_SRC}/${name}")
        list(APPEND BITBULLY_SOURCES "${BITBULLY_SRC}/${name}")
    endif ()
endforeach ()

add_executable(bitbully_bench
        benchmark.cpp
        ${BITBULLY_SOURCES}
        "${REPO_ROOT}/thirdParty/connect4/Solver.cpp")

# BITBULLY_SRC first, so that its headers are used. The repository root is
# only needed for <thirdParty/connect4/Solver.hpp>.
target_include_directories(bitbully_bench PRIVATE "${BITBULLY_SRC}" "${REPO_ROOT}")
