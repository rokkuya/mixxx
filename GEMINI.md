# Mixxx Project Overview

Mixxx is Free DJ software that gives you everything you need to perform live DJ mixes. It works on GNU/Linux, Windows, and macOS.

## Technologies
- **Language:** C++ (C++20)
- **Framework:** Qt 6
- **Build System:** CMake
- **Tests:** Google Test / Google Mock
- **Scripting:** JavaScript (for controller mappings)
- **UI:** QML & Qt Widgets

## Building and Running

### Environment Setup
Before building, you must set up the dependencies for your platform using the provided scripts in the `tools/` directory:

- **Windows:** `tools\windows_buildenv.bat`
- **macOS:** `source tools/macos_buildenv.sh setup`
- **Debian/Ubuntu:** `tools/debian_buildenv.sh setup`
- **Fedora:** `tools/rpm_buildenv.sh setup`
- **Flatpak:** `tools/flatpak_buildenv.sh setup`

### Build Commands
```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Running Mixxx
After a successful build, the `mixxx` executable will be in the `build` directory.
```bash
./mixxx
```

### Running Tests
Mixxx uses Google Test for unit testing. The test executable is named `mixxx-test`.
```bash
# Build the test executable
cmake --build . --target mixxx-test

# Run all tests
./mixxx-test

# Alternatively, use ctest (gtest_discover_tests is used)
ctest
```

### Benchmarking
```bash
# Build and run benchmarks
cmake --build . --target mixxx-benchmark
```

## Development Conventions

### Coding Style
- **C++:** Adheres to the `.clang-format` and `.clang-tidy` configurations.
- **JavaScript:** Uses ESLint (see `eslint.config.cjs`).
- **Python:** Uses Flake8 (see `.flake8`).
- **QML:** Uses `qmlformat` (see `.qmlformat.ini`).
- **pre-commit:** The project uses `pre-commit` hooks to enforce style. Install them with:
  ```bash
  pre-commit install
  pre-commit install -t pre-push
  ```

### Git Workflow
- **Branching:** Create a new branch for each feature or bug fix.
- **Commits:**
  - Keep commits small and focused.
  - Every commit must build (for `git bisect` support).
  - Wrap commit messages at 72 characters.
  - Prefer merging over rebasing for public pull requests.
- **Targeting:**
  - Bug fixes for the current stable version should target the stable branch (e.g., `2.4`).
  - New features and cleanup should target the `main` branch.

### Testing Policy
- Always add tests for new features or bug fixes.
- Ensure all tests pass locally before submitting a pull request.
- CI (GitHub Actions) will run tests on all PRs.

## Directory Structure
- `src/`: Main source code.
  - `test/`: Unit tests.
  - `controllers/`: Controller mapping logic.
  - `library/`: Music library management.
  - `engine/`: Audio engine.
  - `qml/`: QML-based UI components.
- `res/`: Resources (skins, controller mappings, images, translations, shaders).
- `lib/`: Third-party libraries.
- `tools/`: Build and development utility scripts.
- `packaging/`: Platform-specific packaging configurations (Debian, Flatpak, Wix, etc.).
- `cmake/`: Custom CMake modules and scripts.
