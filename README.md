# OpenMat

**OpenMat** is a fast, lightweight, free and open-source numerical computing environment and programming language compatible with MATLAB scripts.

Engineered from scratch in modern **C++20** with **OpenGL / GLFW / Dear ImGui (docking)**, **ImPlot**, **Eigen**, and optional **NVIDIA CUDA** GPU acceleration.

---

## Key Features

- **Lightweight & Fast**: Native C++ executable with near-instant startup time and minimal memory footprint.
- **MATLAB-like Desktop IDE**:
  - Dockable panel layout: **Editor**, **Command Window (`fx >>`)**, **Workspace Variable Inspector**, **Current Folder Explorer**, and **Command History**.
  - Integrated hardware-accelerated **Interactive 2D Plot Figures** powered by **ImPlot**.
  - Script editor with **Run (F5)** execution.
- **CLI REPL (`omat.exe`)**: Headless command-line interface for terminal workflows, scripting, and batch runs (`omat script.m`).
- **Core Numerical Engine**:
  - Full N-dimensional array system with column-major ordering and **Copy-on-Write (COW)** semantics.
  - Linear algebra powered by **Eigen 3.4**: Matrix multiplications, decompositions (`inv`, `det`, `rank`, `A \ b` solver).
  - Trigonometric, exponential, and reduction functions (`sin`, `cos`, `tan`, `exp`, `log`, `sum`, `mean`, `min`, `max`).
- **GPU Acceleration**:
  - Seamless GPU transfers with `gpuArray()` and `gather()`.
  - Queries system GPU with `gpuDevice` (CUDA 13+ support).

---

## Building from Source

### Requirements
- **Windows**: Visual Studio 2022/2026 (MSVC) with C++20 support
- **CMake**: Version 3.25 or higher
- **Ninja**: Build system
- **CUDA Toolkit** (Optional): CUDA 12 or 13 for GPU acceleration

### Single-Command Build (Windows)
Run the automated build script:
```cmd
scripts\build.bat
```

To build with CUDA GPU acceleration enabled:
```cmd
scripts\build.bat --cuda
```

### Running OpenMat
- **Desktop IDE**:
  ```cmd
  .\build\ninja-release\ide\openmat_ide.exe
  ```
- **Command-Line REPL**:
  ```cmd
  .\build\ninja-release\cli\omat.exe
  ```
- **Run a Script Directly**:
  ```cmd
  .\build\ninja-release\cli\omat.exe stdlib\demo.m
  ```
- **Run Automated Tests**:
  ```cmd
  ctest --test-dir build\ninja-release --output-on-failure
  ```

---

## License
OpenMat is released under the **MIT License**. See [LICENSE](LICENSE) for details.
MATLAB® is a registered trademark of The MathWorks, Inc. OpenMat is an independent open-source project.
