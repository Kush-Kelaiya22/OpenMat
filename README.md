# OpenMat (MPLab)

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B20)
[![CMake](https://img.shields.io/badge/CMake-3.25%2B-064F8C.svg)](https://cmake.org)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Version](https://img.shields.io/badge/Version-1.0.0-brightgreen.svg)](CMakeLists.txt)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg)](#building-from-source)

**OpenMat** is a high-performance, open-source technical computing environment and numerical computing platform engineered in modern C++20. Designed as an unbloated, lightning-fast alternative to MATLAB®, OpenMat combines an intuitive vectorized scripting language with an interactive desktop IDE, real-time 2D and 3D hardware-accelerated plotting, and direct GPU/CPU computational backends.

---

## Key Features

### 1. Vectorized Numerical Engine (`core`)
* **MATLAB-Compatible Scripting Syntax**: Matrix literals `[1, 2; 3, 4]`, range expressions `1:0.1:10`, row-major/column-major conversions, multi-dimensional tensor indexing, and element-wise array operations (`.*`, `./`, `.^`).
* **Linear Algebra & Decompositions**: Direct Eigen 3.4 integration supporting matrix inverses (`inv`), determinants (`det`), eigenvalues (`eig`), SVD (`svd`), LU (`lu`), QR (`qr`), and Cholesky (`chol`).
* **Dynamic Workspace Session**: Real-time variable inspection (`who`, `whos`), execution history, variable scoping, and execution control (`clear`, `clc`, `format`).

### 2. Modern Desktop IDE (`ide`)
* **Docking Workspace**: Multi-window layout powered by Dear ImGui with docking support (Editor, Command Window, Workspace Inspector, Current Folder Explorer, History, and Plot figures).
* **Authentic MATLAB Themes**: Pixel-calibrated **MATLAB Light** and **MATLAB Dark** themes matching MathWorks' official palette (no synthetic or neon tones).
* **Distraction-Free Editor**: Clean empty-state start without unwanted scratch buffers; scripts load on click directly from the file explorer. Real-time MATLAB syntax highlighting, line numbers, and breakpoints.
* **Responsive Scaling**: Integrated UI and font scaling supporting high-DPI displays and variable font sizing without UI overlap or clipping.

### 3. Interactive 2D & 3D Visualization
* **2D Graphics (`Figure 1`)**: Multi-series plotting, interactive mouse-wheel zoom, box zoom, gridline toggles, intersection detection, data inspection pins, and high-DPI frame capture.
* **3D Surface & Curve Graphics (`Figure 2`)**:
  - **Identical Square Backdrop Planes**: Three orthogonal bounding planes (XY, XZ, YZ) of equal size ($2L \times 2L$) with dynamic grid meshes and zoom-adaptive tick numbering.
  - **Angle-Adaptive Projection**: Backdrop planes dynamically shift to the back of the bounding cube from any camera viewing angle (including front-facing views), ensuring lines and surfaces remain unobstructed.
  - **Calibrated Orbit Controls**: Un-inverted, natural mouse orbit drag rotation around both the Z (azimuth) and horizontal (elevation) axes.
  - **Colormaps & Shading**: Parula, Viridis, Jet, Turbo, and Desmos colormaps with specular gloss and dual-tone surface lighting.

### 4. Compressed Media Export (`ide/media_export`)
* **Ultra-Compact Motion JPEG (`MJPG`) Video Recording**: Multi-frame animations and 360° turntable sweeps compress to compact AVI files (~5–15 MB for multi-second clips vs. >1 GB uncompressed) with zero quality loss and exact RGB color fidelity.
* **Crisp Image Snapshots**: Single-click lossless PNG snapshots for reports and publications.

---

## Architecture Overview

```text
MPLab / OpenMat
├── core/               # Mathematical engine, numerical types, parser, session
│   ├── include/openmat/# Public headers (Array, Dims, Session, Version)
│   └── src/            # Implementation of interpreter, functions, linear algebra
├── backend/            # Multi-device hardware abstraction (CPU / CUDA GPU hooks)
├── ide/                # Dear ImGui desktop application
│   ├── app.cpp         # Main dockspace, menu bar, and window coordination
│   ├── editor.cpp      # MATLAB syntax editor with authentic color palettes
│   ├── cmd_terminal.cpp# Interactive REPL command window
│   ├── plot2d.cpp      # ImPlot 2D graph renderer and export
│   ├── plot3d.cpp      # 3D surface/curve engine with dynamic backdrop planes
│   ├── media_export.cpp# High-efficiency Motion JPEG video & PNG image exporter
│   └── font_manager.cpp# High-DPI font scanning and rasterization
├── cli/                # Lightweight command-line interpreter binary
├── tests/              # GoogleTest test suite
└── scripts/            # Build and packaging automation scripts
```

---

## Building from Source

### Prerequisites
* **C++20 Compliant Compiler**:
  - Windows: Visual Studio 2022 / 2026 (MSVC v143+)
  - Linux: GCC 11+ or Clang 14+
  - macOS: Apple Clang 14+
* **CMake 3.25 or newer**
* **Ninja** (recommended)

### Windows (Automated Build & Test)
Run the provided unified build script from a standard command prompt or terminal:
```cmd
scripts\build.bat
```
This script initializes the MSVC x64 developer environment, configures CMake via Ninja, compiles all targets in Release mode, and runs the entire automated test suite.

### Manual CMake Build
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

The resulting binaries will be available at:
* IDE: `build/ide/openmat_ide` (`.exe` on Windows)
* CLI: `build/cli/openmat_cli` (`.exe` on Windows)

---

## Automated Testing

OpenMat includes an extensive suite of automated tests covering mathematical correctness, memory semantics, GUI lifecycle, and media compression:

```bash
ctest --test-dir build --output-on-failure
```

Test coverage includes:
* `OpenMatCore`: Versioning and metadata contracts.
* `OpenMatDims`: Multi-dimensional tensor sizing and subscript indexing.
* `OpenMatBuffer` & `OpenMatArray`: Zero-allocation copy-on-write semantics and vector operations.
* `OpenMatValue`: Linear algebra and numerical operations.
* `OpenMatSession`: Script execution, workspace retention, and plot callbacks.
* `OpenMatPlot2D`: ImPlot setup lifecycle and assert-free rendering under zoom/pan.
* `OpenMatPlot3D`: Dynamic backdrop planes and calibrated camera projections.
* `OpenMatMediaExport`: Motion JPEG video compression and file size benchmarks.
* `OpenMatEditor`: Empty-state defaults and file load/save workflows.

---

## Keyboard Shortcuts

| Shortcut | Action |
| :--- | :--- |
| `Ctrl + N` | New Script |
| `Ctrl + O` | Open File Dialog |
| `Ctrl + S` | Save Current Script |
| `Ctrl + Shift + S` | Save As... |
| `Ctrl + W` | Close File |
| `Ctrl + ,` | Preferences & Settings |
| `Ctrl + Shift + D` | Toggle Dark / Light Theme |
| `Ctrl + Shift + L` | Reset Desktop Layout |
| `F5` | Run Full Script in Editor |
| `F9` | Evaluate Selected Code |
| `F12` | Toggle Breakpoint at Cursor |
| `Ctrl + L` | Clear Command Window (`clc`) |
| `F1` | Open Documentation & Keyboard Shortcuts |

---

## License

OpenMat is licensed under the [MIT License](LICENSE).
Copyright (c) 2026 OpenMat Contributors.
