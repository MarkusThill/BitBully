# Development (Basic)

## 1. Clone the repository

```bash
git clone https://github.com/MarkusThill/BitBully.git
cd BitBully
git submodule update --init --recursive   # Initialize and update submodules
```

BitBully uses submodules, so make sure to always clone with them initialized.
If you already cloned earlier without them, run:

```bash
git submodule update --remote --merge
```

## 2. Install uv

The project uses [uv](https://docs.astral.sh/uv/) to manage the development
environment. On Linux and macOS:

```bash
curl -LsSf https://astral.sh/uv/install.sh | sh
```

See the [installation guide](https://docs.astral.sh/uv/getting-started/installation/)
for Windows and other options.

## 3. Install development dependencies

```bash
uv sync --python 3.12 # the Python version used in CI
```

Later, a plain `uv sync` is enough to update the environment.

This creates `.venv`, builds the C++ extension, and installs BitBully in
editable mode plus the development tools (Ruff, ty, pytest, coverage,
Commitizen, prek, and Zensical) in the versions recorded in `uv.lock`. A C++
compiler and CMake are required.

Prefix commands with `uv run` to run them in this environment. You can also
activate it with `source .venv/bin/activate` (Windows: `.\.venv\Scripts\activate`)
and leave the prefix out.

`uv run` and `uv sync` rebuild the extension when the C++ sources, the main
CMake files, `setup.py`, or `pyproject.toml` have changed. To force a rebuild:

```bash
uv sync --reinstall-package bitbully
```

To also install the optional GUI dependencies, use `uv sync --extra gui`.

If uv warns that it failed to hardlink files, its cache and the project are on
different filesystems, which is common in Codespaces and containers. The
installation still works. Set `UV_LINK_MODE=copy` to hide the warning.

If you have an older `venv/` created with pip, deactivate it first. Delete it
only after reinstalling the Git hooks in the next step, because the old hooks
may still point to it.

### Changing dependencies

Development dependencies are listed under `[dependency-groups]` in
`pyproject.toml`. Commit `uv.lock` together with every dependency change; CI
fails if the two do not match.

```bash
uv add --dev <package>               # add a development dependency
uv lock --upgrade-package <package>  # update one locked package
uv lock --upgrade                    # update all locked packages
```

## 4. Install Git hooks (prek)

Prek uses the existing `.pre-commit-config.yaml`; no configuration conversion
is needed. The type-check hook calls `uv`, so `uv` must be on your `PATH`.

```bash
uv run prek install --hook-type pre-commit --hook-type commit-msg --hook-type pre-push
```

This activates:

- **pre-commit stage**: formatting, linting, and static checks before each commit
- **commit-msg**: Commitizen / conventional commit message validation
- **pre-push**: Commitizen branch and commit checks before pushing

To run all hooks manually, as CI does:

```bash
uv run prek run --all-files
```

To run the type checker directly:

```bash
uv run ty check src/bitbully
```

## 5. Running tests

```bash
uv run pytest tests/ -vv
```

To test with another Python version without changing `.venv`:

```bash
uv run --isolated --python 3.11 --no-dev --group test pytest tests/
```

## 6. Building the package locally (optional)

Build the source distribution and a wheel for one Python version:

```bash
rm -rf dist/ # remove old builds
uv build --python 3.12
```

Run the tests against the built wheel instead of the source folder. This also
catches files that are missing from the package:

```bash
uv run --isolated --no-project --python 3.12 --with dist/*.whl --with pytest pytest tests/
```

Build and test a single release-style Linux wheel with cibuildwheel, which
requires Docker:

```bash
uv run cibuildwheel --only cp312-manylinux_x86_64 --output-dir dist
```

Without `--only`, cibuildwheel builds all configured wheels for the current
platform. This takes a while, and the wheel workflow does it for every pull
request.

Check the package metadata and the README rendering:

```bash
uvx twine check --strict dist/*
```

# Testing and CI

## Running Tests

Run unit tests using `pytest`:

```bash
uv run pytest tests/
```

For more detailed output:

```bash
uv run pytest tests/ -v          # verbose: show each test
uv run pytest tests/ -vv         # very verbose: show full node IDs
```

Run only tests matching a pattern:

```bash
# A boolean expression that selects tests:
#   - containing the substring board
#   - but not containing the substring slow
uv run pytest tests/ -k "board and not slow"
```

```bash
uv run pytest tests/test_opening_book_core.py
```

Run a specific test case:

```bash
uv run pytest tests/test_board_core_basic.py::test_can_win_1
```

Stop after the first failure:

```bash
uv run pytest tests/ -x
```

Run with coverage (requires `pytest-cov`):

```bash
uv run pytest tests/ --cov=bitbully --cov-report=term-missing
```

## GitHub Actions

This project uses GitHub Actions to build and test the library. The wheel
workflow runs on pull requests to `master` and builds/tests wheels for Linux,
macOS, and Windows. It also builds a source distribution.

Pull-request and manually dispatched runs do not publish packages. Pushing a
version tag starting with `v` starts the release workflow, which publishes
stable releases to PyPI and prereleases to TestPyPI.

A separate workflow runs the prek hooks, including Ruff and ty, on pull requests
and on pushes to `master`.

The workflows are found under `.github/workflows/`. Documentation pull requests
build Doxygen and the Zensical site without deploying it. Stable version tags
build and deploy the documentation.

---

# Contributing

Contributions are welcome! Follow these steps:

1. Fork the repository.
2. Create a new branch for your changes:
   ```bash
   git checkout -b feature-name
   ```
3. [Install uv](#2-install-uv), then the development dependencies:
   ```bash
   uv sync
   ```
4. Install prek hooks:
   ```
   uv run prek install --hook-type pre-commit --hook-type commit-msg --hook-type pre-push
   ```
5. Commit your changes:
   ```bash
   git commit -m "feat: Add feature or fix description"
   ```
6. Push to your branch:
   ```bash
   git push origin feature-name
   ```
7. Open a pull request.

---


# Development

## Usual Push Procedure

If possible, also try the build on a windows-native machine since there are some subtle differences in the build process:

```bash
uv sync
uv run pytest tests/ # ensure that tests run through
rm -rf dist/ # remove old builds
uv build # local build should pass
uv run cibuildwheel --output-dir dist # now build for the other specified platforms
uvx twine check --strict dist/* # optional: check package metadata and README rendering
git add -u # or add whatever you want to commit
uv run prek run # make sure that this passes
git commit -m "fix|feat|docs|...: message" # commit using semantic versioning
uv run cz bump --dry-run
uv run cz bump
git push --atomic origin master vx.x.x # make sure that you set the correct version
# build will now be performed on GitHub Runners
```

## Merging and Releasing

Merging a pull request does not publish a release. The workflow in
`.github/workflows/wheels.yml` publishes only when a version tag starting with
`v` is pushed. After the pull request has been reviewed and its required checks pass:

1. Merge the pull request into `master` using GitHub or `gh pr merge`.
2. Update the local branch and make sure it is clean:

   ```bash
   git switch master
   git pull --ff-only origin master
   git status --short
   ```

3. Preview the version bump, then apply it. Commitizen selects the bump from
   the conventional commits since the previous tag; review the preview and use
   an explicit option such as `--increment minor` only when that is the
   intended release level.

   ```bash
   uv run cz bump --dry-run
   uv run cz bump
   ```

   `cz bump` updates the configured version files and `uv.lock`, creates a release commit,
   and adds the corresponding `v...` tag. Check the resulting commit and tag
   before publishing them:

   ```bash
   git status --short
   git log -1 --oneline
   git describe --tags --exact-match HEAD
   ```

4. Push the release commit and its tag together. This pushes the exact tag
   attached to `HEAD` and avoids publishing only one of them:

   ```bash
   git push --atomic origin master "$(git describe --tags --exact-match HEAD)"
   ```

5. Confirm that the workflow started and watch its result:

   ```bash
   gh run list --workflow=wheels.yml --limit 5
   gh run watch <run-id> --exit-status
   ```

   Stable `v...` tags build wheels for the configured platforms and an sdist,
   then publish to PyPI after the jobs succeed. Prerelease tags publish to
   TestPyPI. They must contain a hyphen, for example `v1.2.3-rc0`: the workflow
   treats a tag without one, such as `v1.2.3rc0`, as a stable release.

In case you run into an error during `cibuildwheel`, like

```
CMake Error: The current CMakeCache.txt directory /project/build/temp.linux-x86_64-cpython-312/CMakeCache.txt is different than the directory /workspaces/BitBully/build/temp.linux-x86_64-cpython-312 where CMakeCache.txt was created. This may result in binaries being created in the wrong place. If you are not sure, reedit the CMakeCache.txt
CMake Error: The source "/project/CMakeLists.txt" does not match the source "/workspaces/BitBully/CMakeLists.txt" used to generate cache.  Re-run cmake with a different source directory.
```

 it might help to clean up old builds:

```bash
rm -rf build/ dist/ src/bitbully/*.so src/bitbully/assets/*.so
```


You can also build pre-release versions like this.

```bash
uv run cz bump --prerelease alpha   # Creates a tag such as v1.2.4-a0
uv run cz bump --prerelease beta
uv run cz bump --prerelease rc
uv run cz bump --prerelease rc --increment minor # To bump the minor version and start a pre-release
```

In this case, after pushing to the repository, only a small build for Python 3.15 (Linux and Windows) is performed and the resulting wheels are pushed to Test-PyPI instead of the real PyPi.

### Generating Python Type Stubs for Pybind11 Modules

To enable type checking for Pybind11 compiled modules, you can generate a **`.pyi` stub file** using `pybind11-stubgen`. For example:

```bash
uv run --with "pybind11-stubgen>=3.0.0" pybind11-stubgen bitbully.bitbully_core -o src/
```

`pybind11-stubgen` 3.0.0 and newer emit fixed-size shape metadata without an
import from the stub-generator package. The checked-in stub widens the
`BoardCore.__eq__` and `BoardCore.__ne__` arguments to `object`, matching the
Python comparison protocol; preserve these signatures when regenerating it.

The generated `.pyi` file contains function and class signatures with type
hints for type checkers such as `ty`.

## Compiler

The code was compiled with:
gcc 13.1.0

### Configure gov-13 to match g++-13/gcc-13

The version of gcov has to match our compiler version, in order to be able to produce coverage reports:

```bash
sudo update-alternatives --install /usr/bin/gcov gcov /usr/bin/gcov-11 50 # for compiler version 11
sudo update-alternatives --install /usr/bin/gcov gcov /usr/bin/gcov-13 100 # for compiler version 13 (as we have here)
sudo update-alternatives --config gcov
```

# Development (Debian-based Systems)

## Install Python 3

uv uses a suitable installed Python or downloads one, so this step is optional.

```bash
sudo apt install python3.12
```

Configure alternatives, if you have other versions of python installed:

```bash
sudo update-alternatives --install /usr/bin/python python /usr/bin/python3.11 1
sudo update-alternatives --install /usr/bin/python python /usr/bin/python3.12 2
sudo update-alternatives --install /usr/bin/python3 python3 /usr/bin/python3.11 1
sudo update-alternatives --install /usr/bin/python3 python3 /usr/bin/python3.12 2

sudo update-alternatives --config python

sudo update-alternatives --config python3
```

## Install Dependencies

[Install uv](#2-install-uv), then run:

```bash
uv sync
```

```bash
uv run prek install --hook-type pre-commit --hook-type commit-msg --hook-type pre-push
```

You can run the hooks manually with:

```bash
uv run prek run
```

## Commitizen

### Bump Version

```bash
uv run cz bump --dry-run # first perform a dry run
uv run cz bump
git push origin tag x.x.x
```

### Push commit and tag atomically

```bash
git push --atomic origin master v0.0.14
```

### Commit types

| Commit Type | Title                    | Description                                                                                                 | Emoji |
|-------------|--------------------------|-------------------------------------------------------------------------------------------------------------|:-----:|
| `feat`      | Features                 | A new feature                                                                                               |   ✨   |
| `fix`       | Bug Fixes                | A bug Fix                                                                                                   |  🐛   |
| `docs`      | Documentation            | Documentation only changes                                                                                  |  📚   |
| `style`     | Styles                   | Changes that do not affect the meaning of the code (white-space, formatting, missing semi-colons, etc)      |  💎   |
| `refactor`  | Code Refactoring         | A code change that neither fixes a bug nor adds a feature                                                   |  📦   |
| `perf`      | Performance Improvements | A code change that improves performance                                                                     |  🚀   |
| `test`      | Tests                    | Adding missing tests or correcting existing tests                                                           |  🚨   |
| `build`     | Builds                   | Changes that affect the build system or external dependencies (example scopes: gulp, broccoli, npm)         |  🛠   |
| `ci`        | Continuous Integrations  | Changes to our CI configuration files and scripts (example scopes: Travis, Circle, BrowserStack, SauceLabs) |  ⚙️   |
| `chore`     | Chores                   | Other changes that don't modify src or test files                                                           |  ♻️   |
| `revert`    | Reverts                  | Reverts a previous commit                                                                                   |  🗑   |

# Publish to PyPI

Releases are published by GitHub Actions, as described in
[Merging and Releasing](#merging-and-releasing). The workflow uses
[trusted publishing](https://docs.pypi.org/trusted-publishers/), so no API token
or `~/.pypirc` file is needed.

## Test a Published Version

`--refresh-package` makes uv check PyPI again, so that it finds a release right
after publishing:

```bash
uv run --isolated --no-project --refresh-package bitbully --with bitbully==x.x.x python -c "import bitbully; print(bitbully.__version__)"
```

For a prerelease on TestPyPI (the index strategy lets uv take newer dependency
versions from PyPI):

```bash
uv run --isolated --no-project --index https://test.pypi.org/simple/ \
  --index-strategy unsafe-best-match --refresh-package bitbully \
  --with bitbully==x.x.xrc0 python -c "import bitbully; print(bitbully.__version__)"
```

## Publish Manually (Fallback)

Use this only if the workflow is unavailable. Create an API token in the
account settings of [TestPyPI](https://test.pypi.org/) or
[PyPI](https://pypi.org/). `uv publish` does not read `~/.pypirc`.

```bash
rm -rf dist/
uv build --sdist
uv run cibuildwheel --output-dir dist # PyPI rejects plain linux_x86_64 wheels from `uv build`
uvx twine check --strict dist/*

export UV_PUBLISH_TOKEN=<your_api_token>
uv publish --publish-url https://test.pypi.org/legacy/ # TestPyPI
uv publish # PyPI
```

TestPyPI and PyPI need separate tokens.

## Compile Libs using CMake

CMake 3.16 or newer is required, including by the GoogleTest submodule.

### Compile and run Google Tests
```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release # run in project root
cmake --build build --target gtest_run --config Release
cd build # navigate into build directory
./gtests/gtest_run # run tests
```

## Updates
### Update pybind11 Submodule

```bash
git -C thirdParty/pybind11 rev-parse --abbrev-ref HEAD && git -C thirdParty/pybind11 describe --tags --always && git -C thirdParty/pybind11 remote -v
git -C thirdParty/pybind11 fetch --tags origin && git -C thirdParty/pybind11 tag --list "v3.*" | tail -n 200 # adapt to v4.* etc., depending on your needs
git -C thirdParty/pybind11 status --porcelain
git -C thirdParty/pybind11 fetch --tags origin
git -C thirdParty/pybind11 tag --list
git -C thirdParty/pybind11 checkout v3.0.1 # adapt to the version that you wish to checkout
git add thirdParty/pybind11
git commit -m "fix: update pybind11 submodule to vx.x.x" # adapt the version in the message
```

### Update GoogleTests Submodule
```bash
git -C thirdParty/googletest rev-parse --abbrev-ref HEAD && git -C thirdParty/googletest describe --tags --always && git -C thirdParty/googletest remote -v
git -C thirdParty/googletest fetch --tags origin && git -C thirdParty/googletest tag --list | sort -V | tail -n 20
git -C thirdParty/googletest status --porcelain # check status
git -C thirdParty/googletest fetch --tags origin # fetch remote tags (if not done already)
git -C thirdParty/googletest checkout vx.x.x # select a tag you want to check out
git add thirdParty/googletest
git commit -m "fix: update googletest submodule to vx.x.x" # adapt the tag here
```

## Update doxygen-awesome-css Submodule
```bash
git -C thirdParty/doxygen-awesome-css rev-parse --abbrev-ref HEAD && git -C thirdParty/doxygen-awesome-css describe --tags --always && git -C thirdParty/doxygen-awesome-css remote -v
git -C thirdParty/doxygen-awesome-css fetch --tags origin && git -C thirdParty/doxygen-awesome-css tag --list | sort -V | tail -n 20


git -C thirdParty/doxygen-awesome-css status --porcelain # 1. Check status
git -C thirdParty/doxygen-awesome-css fetch --tags origin # 2. Fetch remote tags (if not already done)
git -C thirdParty/doxygen-awesome-css checkout vx.x.x # 3. Checkout a tag (e.g., v2.5.0 for the latest)
git add thirdParty/doxygen-awesome-css # 4. Update superproject reference
git commit -m "fix: update doxygen-awesome-css submodule to vx.x.x"
git push origin HEAD # 5. Push
```


## Cheatsheet: Most Useful Commands

### **Version Control (Git)**

1. `git status` – Check repository status.
2. `git add -u` – Stage all changes.
3. `git add <files>` – Stage specific files.
4. `git commit -m "<message>"` – Commit changes with a message.
5. `git commit --amend` – Modify the last commit.
5. `git push --atomic origin master v<version>` – Atomically pushes master branch and tags
6. `git push` – Push changes to the remote repository.
7. `git tag -l`, `git tag --list` – List tags.
8. `git tag -d <tag>` – Delete a local tag.
9. `git push origin --delete <tag>` – Delete a remote tag.
10. `git diff` – Show differences between changes.
11. `git fetch` – Fetch changes from the remote repository.
11. `git fetch upstream` – Fetches changes from the upstream repository
12. `git rebase <branch>` – Rebase the current branch.
13. `git merge <branch>` – Merge a branch into the current branch.
14. `git merge upstream/main` – Merge changes from upstream/main branch
15. `git checkout <file>` – Revert changes in a specific file

### **Git Submodule Commands**

1. `git submodule status` – Show the status of submodules.
2. `git submodule add <repo-url> <path>` – Add a new submodule.
3. `git submodule update --init --recursive` – Initialize and update submodules.
4. `git submodule add -b <branch> <repo-url> <path>` – Add a submodule tracking a specific branch.

### **Formatting and Linting**

1. `uv run ruff format <file>` – Format Python code using Ruff.
2. `uv run ruff format .` – Format all files using Ruff
3. `uv run ruff check --fix` – Run Ruff checks and apply automatic fixes
4. `uv run ruff check --unsafe-fixes --fix` – Run Ruff checks with unsafe fixes
5. `uv run ruff format notebooks/*` – Format Jupyter notebook files
6. `uv run ruff clean` – Clean Ruff cache and temporary files
2. `clang-format <file>` – Format C++ code using Clang-Format.

### **CMake Commands**

1. `cmake --version` – Check the version of CMake.
2. `cmake <options>` – Generate build files based on `CMakeLists.txt`.

### **Testing and Debugging**

1. `gdb --version` – Check the version of GDB (GNU Debugger).
2. `gdb <program>` – Debug a program.

### **Python Environment Management**

1. `python3 --version` – Check Python version.
2. `uv sync` – Create or update `.venv` from `uv.lock`.
3. `uv run <command>` – Run a command in the project environment.
4. `source .venv/bin/activate` – Activate the virtual environment.
5. `deactivate` – Deactivate the virtual environment.

### **Dependency and Package Management**

1. `uv add <package>` – Add a runtime dependency.
2. `uv add --dev <package>` – Add a development dependency.
3. `uv remove --dev <package>` – Remove a development dependency.
4. `uv lock --upgrade` – Update all locked packages.
5. `uv tree` – Show the dependency tree.
6. `uv pip list` – List installed packages.
7. `uv run --isolated --no-project --with /path/to/<package.whl> python` – Try a locally built wheel.
8. `gem install <gem>` – Install a Ruby gem.
9. `bundle install` – Install Ruby gem dependencies.

### **Building and Publishing Python Packages**

1. `uv build` – Build the source distribution and a wheel.
2. `uv build --wheel` – Build only the wheel package.
3. `uv build --sdist` – Build only the source distribution.
4. `uvx twine check --strict dist/*` – Check package metadata and README rendering.

### **CIBuildWheel**

1. `uv run cibuildwheel --output-dir <dir>` – Build Python wheels for multiple platforms.
2. `uv run cibuildwheel --output-dir <dir> --verbose` – Build wheels with detailed output.
3. `uv run cibuildwheel --output-dir <dir> --platform <platform>` – Specify a platform for the build (e.g., `linux`, `macos`,
   or `windows`). However, usually, defined in the `pyproject.toml`.

### **Prek Commands**

1. `uv run prek install --hook-type <type>` – Install a Git hook (e.g., `commit-msg`, `pre-push`).
2. `uv run prek update` – Update hook repository revisions in `.pre-commit-config.yaml`.
3. `uv run prek run --all-files` – Run hooks on all tracked files.

### **Testing and CI/CD**

1. `uv run prek install` – Install prek Git hooks.
2. `uv run prek run` – Run the applicable hooks.
3. `ctest` – Run CMake-based tests.
4. `uv run cibuildwheel --output-dir dist` – Build Python wheels.

### **Commitizen (cz)**

1. `uv run cz init` – Initialize Commitizen configuration.
2. `uv run cz bump` – Automate version bump.
3. `uv run cz bump --dry-run` – Simulate version bump.

### **Doxygen**

1. `apt show doxygen` – Display details about the distribution package.
2. `doxygen --version` – Check the installed version.
3. `doxygen Doxyfile` – Generate the C++ reference in `docs/cpp/html/`.
4. `doxygen -w html header.html footer.html style.css` – Generate templates for
   customizing Doxygen's output.

Install the same Doxygen version used by CI on Debian/Ubuntu:

```bash
sudo apt-get update
sudo apt-get install -y graphviz wget
wget -q "https://github.com/doxygen/doxygen/releases/download/Release_1_18_0/doxygen-1.18.0.linux.bin.tar.gz" \
  -O /tmp/doxygen-1.18.0.linux.bin.tar.gz
tar -xzf /tmp/doxygen-1.18.0.linux.bin.tar.gz -C /tmp
sudo make -C /tmp/doxygen-1.18.0 install
doxygen --version
```

### **Configuration and Logs**

1. `nano ~/.bashrc` – Edit the bash configuration file.
2. `cat <file>` – View file contents.
3. `uv pip show <package>` – Display package details.
4. `sudo apt install <package>` – Install a package using APT.

### **Documentation site: Zensical**

Zensical builds and serves the documentation site. It reads the existing
`mkdocs.yml` configuration; the filename is retained for compatibility, but
MkDocs is no longer used.

From the repository root, run:

```bash
uv sync
git submodule update --init --recursive
```

To generate the C++ reference and build the complete site:

```bash
doxygen Doxyfile
uv run zensical build
```

To preview the site locally:

```bash
uv run zensical serve
```

Open `http://127.0.0.1:8000` in a browser. `doxygen Doxyfile` writes the C++
HTML reference into `docs/cpp/html/`, which Zensical includes in the site.
The site enables instant navigation with a progress indicator, anchor tracking,
top-level navigation tabs, and highlighted search matches. When reviewing it,
check page transitions (including into and out of the C++ reference), browser
back/forward, heading links while scrolling, search results, and the navigation
layout on both desktop and mobile.

### **Node.js and NPM**

1. `nvm install <version>` – Install a specific Node.js version.
2. `node -v` – Check Node.js version.
3. `npm -v` – Check NPM version.
4. `npm install --save-dev <package>` – Install a development dependency.
5. `npx prettier . --check` – Check code formatting with Prettier.
6. `npx prettier . --write` – Format code with Prettier.

### **Docker**

1. `docker compose pull` – Pull updated images for the services.
2. `docker compose up` – Start Docker Compose services.
3. `docker compose up --help` – Display help for Docker Compose.

### **Ruby and Rbenv**

1. `rbenv install <version>` – Install a specific Ruby version.
2. `rbenv local <version>` – Set a local Ruby version for a project.
3. `gem install bundle` – Install the Bundler gem.
4. `bundle install` – Install Ruby project dependencies.

### **Jekyll**

1. `bundle exec jekyll serve --incremental` – Run a Jekyll server incrementally.
2. `bundle exec jekyll serve --lsi` – Run Jekyll with LSI (Latent Semantic Indexing).
3. `bundle install` – Install dependencies from the Gemfile.

### **Miscellaneous**

1. `ls` – List directory contents.
2. `cd <path>` – Change directory.
3. `history | grep <keyword>` – Search command history.
4. `htop` – Display interactive process viewer.
5. `tmux` – Start a new tmux session.

---

# GitHub Snake

<h1 align="center">
<img src="https://raw.githubusercontent.com/MarkusThill/snk/refs/heads/manual-run-output/only-svg/github-contribution-grid-snake.svg" alt="https://raw.githubusercontent.com/MarkusThill/snk/refs/heads/manual-run-output/only-svg/github-contribution-grid-snake.svg" width="90%" >
</h1><br>
