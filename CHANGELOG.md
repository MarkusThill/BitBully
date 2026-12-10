## v0.1.1 (2026-12-10)

### Feat

- reject moves after a win, add row-major to_array, seed C++ tests (#12)
- add a seed to random_board and reject impossible positions (#10)

### Perf

- load opening books faster and require bitbully-databases>=0.1.0 (#11)

## v0.1.0 (2026-12-09)

### Feat

- drop Python 3.10 and add PyPy 3.12 wheels (#8)

## v0.0.82 (2026-12-08)

## v0.0.81 (2026-12-08)

### Fix

- adopt prek and ty with binding stub checks (#6)

## v0.0.80 (2026-12-08)

### Feat

- add support for python 3.15✨ (#2)

## v0.0.79 (2026-06-17)

### Fix

- Switch pybind11 submodule URL to HTTPS

## v0.0.78 (2026-04-18)

### Fix

- addressed issues with too large buttons in gui

## v0.0.77 (2026-04-12)

### Fix

- add column labels to gui

## v0.0.76 (2026-02-22)

### Fix

- corrected a lot of mistakes of an incompetent opus-4.6
- removed irrelevant test
- added possibility to limit search depth

## v0.0.75 (2026-01-25)

### Fix

- added core function to set bitboard directly
- add a core function to return internal board state

## v0.0.74 (2025-12-30)

### Fix

- added active player to gui
- get column heights
- updated readme
- allow to reset transtable in benchmark

## v0.0.73 (2025-12-29)

### Fix

- added textarea in GUI and copy move sequence
- added timings to gui
- corrected aligment of dropboxes
- add agent selection to gui
- Added interface class for solvers
- Added interface class for solvers
- problem with deactivated buttons
- adapted the widget a bit

## v0.0.72 (2025-12-27)

### Fix

- added tests for docstrings in stub
- add missing docs file

## v0.0.71 (2025-12-26)

### Fix

- add support for python 3.14
- bump version of cibuildwheel

## v0.0.70 (2025-12-26)

### Fix

- fixed few issues with python versions
- corrected typehints and docs
- added best_move method
- updated bitbully solver

## v0.0.69 (2025-12-23)

### Fix

- use only one macos runner (2)

## v0.0.68 (2025-12-23)

### Fix

- use only one macos runner

## v0.0.67 (2025-12-23)

### Fix

- update setup.py for python_executable

## v0.0.66 (2025-12-23)

### Fix

- tell cmake to use correct python (2)

## v0.0.65 (2025-12-23)

### Fix

- tell cmake to use correct python

## v0.0.64 (2025-12-23)

### Fix

- fix problem with circular import (4)

## v0.0.63 (2025-12-23)

### Fix

- fix problem with circular import (4)

## v0.0.62 (2025-12-23)

### Fix

- fix problem with circular import (3)

## v0.0.61 (2025-12-23)

### Fix

- fix problem with circular import (2)

## v0.0.60 (2025-12-23)

### Fix

- fix problem with circular import

## v0.0.59 (2025-12-22)

### Fix

- added some methods to bitbully class
- fixed few missing functions in pyc file
- added some tests for legalMoves

## v0.0.59-a2 (2025-11-29)

### Fix

- update doxygen-awesome-css submodule to v2.4.1
- update googletest submodule to v1.17.0

## v0.0.59-a1 (2025-11-29)

### Fix

- update pybind11 submodule to v3.0.1
- replace old macos-13 runners with macos-14
- adapted legal_moves method in board

## v0.0.59-a0 (2025-11-24)

### Fix

- allow to order and generate non-losing moves
- renamed a clunky function name
- add board method to generate valid moves as column indexes
- merged 2 similar functions with args switch
- added several missing board functions
- removed redundant binding
- added more functions to the board class and more docs

## v0.0.58 (2025-11-16)

## v0.0.58-a1 (2025-11-16)

### Fix

- build pre-release wheels for python 3.12 from now

## v0.0.58-a0 (2025-11-16)

### Fix

- moved opening databases to external package
- worked on docs and smaller fixes

## v0.0.57 (2025-11-01)

### Fix

- adjusted readme

## v0.0.56 (2025-10-31)

### Fix

- added a getting-started jupyter notebook

## v0.0.56-a7 (2025-10-31)

### Fix

- added some own doc tests
- added some additional play functions

## v0.0.56-a6 (2025-09-27)

### Fix

- added some additional cpp setboard methods

## v0.0.56-a5 (2025-09-27)

### Fix

- added some additional cpp setboard methods

## v0.0.56-a4 (2025-09-27)

### Fix

- remove mypy

## v0.0.56-a3 (2025-09-27)

### Fix

- pyrefly fixes

## v0.0.56-a2 (2025-09-27)

## v0.0.56-a1 (2025-09-27)

## v0.0.56-a0 (2025-09-24)

### Fix

- deprecated warning
- adapted import scheme for wrapper classes
- updated docs a bit
- removed unnecessary file
- smaller fixes in wrapper classes
- first draft of the bitbully wrapper classes

## v0.0.55 (2025-09-20)

### Fix

- updated doxygen version

### Refactor

- renamed the core components

## v0.0.55-a2 (2025-09-20)

### Fix

- ensure that particular python version is installed under all os during build

## v0.0.55-a1 (2025-09-20)

### Fix

- ensure that particular python version is installed under all os during build

## v0.0.55-a0 (2025-09-20)

### Fix

- updated cibuildwheel to 3.1.4 in github workflow
- remove pypy build for old python versions 3.8 and 3.9
- added copy function and tests to board class

## v0.0.54 (2025-09-17)

### Fix

- added some more tests for opening books
- changed test to work without numpy

## v0.0.54-a6 (2025-09-16)

### Fix

- added tests and removed irrelevant bindings

## v0.0.54-a5 (2025-09-15)

### Fix

- wheels workflow
- wheels workflow

## v0.0.54-a4 (2025-09-15)

### Fix

- cmake multi platform workflow

## v0.0.54-a3 (2025-09-15)

### Fix

- cmake multi platform workflow

## v0.0.54-a2 (2025-09-15)

### Fix

- added few tests

## v0.0.54-a1 (2025-09-15)

### Fix

- do not build pre-releases for macos (expensive)
- added pydoclint
- added some docs on mkdocs
- added badge to notebooks

## v0.0.53 (2025-09-14)

### Fix

- updated several dependencies

## v0.0.52 (2025-09-14)

### Fix

- remove numpy from tests due to slow install on certain runners

## v0.0.51 (2025-09-14)

### Fix

- loosen version requirement for numpy in cibuildwheel tests

## v0.0.50 (2025-09-14)

### Fix

- add accidentally removed win32-skips again

## v0.0.49 (2025-09-14)

### Fix

- pinned numpy version for cibuildwheel tests

## v0.0.54-a0 (2025-09-15)

### Fix

- do not build pre-releases for macos (expensive)
- added pydoclint
- added some docs on mkdocs
- added badge to notebooks

## v0.0.53 (2025-09-14)

### Fix

- updated several dependencies

## v0.0.52 (2025-09-14)

### Fix

- remove numpy from tests due to slow install on certain runners

## v0.0.51 (2025-09-14)

### Fix

- loosen version requirement for numpy in cibuildwheel tests

## v0.0.50 (2025-09-14)

### Fix

- add accidentally removed win32-skips again

## v0.0.49 (2025-09-14)

### Fix

- pinned numpy version for cibuildwheel tests

## v0.0.49-a0 (2025-09-14)

## v0.0.48 (2025-09-14)

### Fix

- change github workflow for pre-releases

## v0.0.47 (2025-09-14)

## v0.0.47-a4 (2025-09-13)

### Fix

- ruff fixes

## v0.0.47-a3 (2025-09-13)

### Fix

- ruff fixes

## v0.0.47-a2 (2025-09-13)

### Fix

- add mssing tests

## v0.0.47-a1 (2025-09-13)

### Fix

- allow fast builds with prereleases 2

## v0.0.47-a0 (2025-09-13)

### Fix

- allow fast builds with prereleases

## v0.0.46 (2025-09-13)

### Fix

- remove support for python3.8 and 3.9
- remove builds for python versions which reached eol

## v0.0.45 (2025-08-13)

### Fix

- make sure bitbully_core is created and added to wheel under windows

## v0.0.44 (2025-08-08)

### Fix

- addressed license issue

## v0.0.43 (2025-08-08)

### Fix

- addressed chrono issue under windows builds

## v0.0.42 (2025-08-08)

### Fix

- addressed chrono issue under windows builds

## v0.0.41 (2025-08-07)

### Fix

- cleanup setup.py for ruff and mypy

## v0.0.40 (2025-08-04)

### Fix

- smaller changes in docs
- added two jupyter notebooks
- clean-up c4 widget

## v0.0.39 (2025-02-17)

### Fix

- run full build pipeline

## v0.0.38 (2025-02-17)

### Fix

- run full build pipeline

## v0.0.37 (2025-02-17)

### Fix

- simple build for pypi

## v0.0.36 (2025-02-17)

### Fix

- simple build for pypi

## v0.0.35 (2025-02-16)

### Fix

- increase build time for cibuildwheels

## v0.0.34 (2025-02-16)

### Fix

- for the first time push to main pypi
- added mkdocs support

## v0.0.33 (2025-02-16)

### Fix

- command line tool for runtime comparisons
- added several cmd line args for main

## v0.0.32 (2025-02-11)

### Fix

- remove fierz' legacy code
- remove legacy code
- add macos-13 to cmake github workflow
- add macos-13 to cmake github workflow
- adapted min macosx deployment target
- increase timeout for build wheels
- adapted min macosx deployment target

## v0.0.31 (2025-02-02)

### Fix

- full cibuildwheel activated again

## v0.0.30 (2025-02-02)

### Fix

- added missing includes

## v0.0.29 (2025-02-02)

### Fix

- add missing databases

## v0.0.28 (2025-02-02)

### Fix

- issues with python bindings in bitbully_core
- various issues with the 8-ply and 12-ply databases
- let gui use opening book

## v0.0.27 (2025-01-28)

### Fix

- always delete artifacts, even if no tag is pushed

## v0.0.26 (2025-01-28)

### Fix

- handle edge cases in opening book access
- added filesystem header for pybind11

## v0.0.25 (2025-01-27)

### Fix

- exposed a few more functions to pybind11

## v0.0.24 (2025-01-27)

### Fix

- added opening book to bitbully agent
- more pedantic compile warnings

## v0.0.23 (2025-01-26)

### Fix

- added some tests for the opening books

## v0.0.22 (2025-01-25)

### Fix

- add fundamental opening book support

## v0.0.21 (2025-01-22)

### Fix

- added scoreMoves function

## v0.0.20 (2025-01-19)

### Fix

- corrected win detection in jupyter gui

## v0.0.19 (2025-01-19)

### Fix

- improve the readme
- add stl support to pybind module
- added haswin bindings and a new setboard function

## v0.0.18 (2025-01-18)

### Fix

- added c4 gui for notebooks
- cleanup in board class

## v0.0.17 (2025-01-15)

### Fix

- minimal build for now
- added new copy button to doxy config
- adapted logo
- added a github badge
- add logo
- added more modern doxygen theme
- fixed cmake build in github workflow
- add doxygen support
- updated connect4 formatting
- removed snake casing from google test dir
- avoid moving under own threats

### Refactor

- renamed example to bitbully_core

## v0.0.16 (2025-01-01)

### Fix

- updated version.h
- fixed update_version script

## v0.0.15 (2025-01-01)

### Fix

- add bindings for bitbully to example

### Refactor

- moved cpp src files

### Perf

- optimzed some code

## v0.0.14 (2024-12-30)

### Fix

- added include-guard
- corrected messy includes

## v0.0.13 (2024-12-30)

### Fix

- minor cleanups
- manually bumped version in setup.py

## v0.0.12 (2024-12-30)

### Fix

- add example file

## v0.0.11 (2024-12-27)

### Fix

- adjusted changelog

## v0.0.10 (2024-12-27)

### Fix

- added pyproject.toml to commitizen version_files

## v0.0.9 (2024-12-27)

### Fix

- fixed some commitizen options
- test version for pypi

## v0.0.8 (2024-12-27)

### Fix

- test for clang compiler fixed
- test for clang compiler fixed
- fix version in script
- fix version in script
- fixed test
- added some config
- added some config
- added a few config files for commitizen
- cleaned up test
- fixed bug getMask function
- added several tests
- ensure that tests pass for now
- add macos support to workflow
- add macos support to workflow
- test binaries all in same folder across op systems
- if-condition for running google tests
- move into google_test directory
- move into google_test directory
- try different path for gtest
- corrected path for binary in test stage
- figure out working directory
- renamed target in github pipeline
- some fixes of the solver
- try to remove gtest_force_shared_crt flag
- try to remove gtest_force_shared_crt flag
- try to remove gtest_force_shared_crt flag
- adjusted cmake files for msvc
- adjusted cmake files for msvc
- adjusted cmake files for msvc
- adjusted cmake files for msvc
- adjusted cmake files for msvc
- adjusted cmake files for msvc
- adjusted cmake files for msvc
- added missing include in third-party lib
