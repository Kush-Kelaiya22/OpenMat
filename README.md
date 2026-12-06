# OpenMat

**OpenMat** is a lightweight, high-performance, open-source alternative to MATLAB written in **C++20** with **Eigen 3.4**, **Dear ImGui**, **ImPlot**, **OpenGL/GLFW**, dynamic **OpenCL / CUDA** GPU acceleration, and **FFmpeg** media export.

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![GitHub Pages](https://img.shields.io/badge/Docs-GitHub%20Pages-0072bd.svg)](https://kush-kelaiya22.github.io/OpenMat/)
[![Release](https://img.shields.io/github/v/release/Kush-Kelaiya22/OpenMat)](https://github.com/Kush-Kelaiya22/OpenMat/releases)

## Key Features
- **MATLAB-Compatible Desktop IDE**: Dockable Editor (with MATLAB syntax highlighting, undo/redo, breakpoints), Command Window (`fx >>` with history), Workspace & Equations browser, Current Folder navigator, Function Browser (`doc` with regex search), and MATLAB Light/Dark themes.
- **2D & 3D Interactive Visualization**:
  - `plot`, `fplot`, `plot3`, `surf`, `mesh`, `fsurf`, `peaks`, `hold on/off`, `title`, `xlabel`, `ylabel`, `zlabel`, `grid`, `axis equal`.
  - Cursor-anchored 2D zoom, intersection detection, 3D dynamic backdrop planes, and detachable figure windows.
- **Equations & Persistence**:
  - Store anonymous functions (`f = @(x) sin(x) + 0.25*x.^2`) and shorthand equations (`g(x, y) = x.^2 + y.^2`).
  - Save/load full workspace variables and equations to `.omat` files (`save` / `load`).
- **Vector & Matrix Math**:
  - Inner/outer vector multiplication, MATLAB R2016b+ implicit expansion, `kron`, `diag`, `trace`, `eig`, `svd`, `norm`, `dot`, `cross`, `rot2d`/`rotx`/`roty`/`rotz`.
  - Regular expressions: `regexp`, `regexpi`, `regexprep`.
- **Parallel & GPU Compute**:
  - Dynamic runtime binding for **OpenCL** (`OpenCL.dll`) and **CUDA** (`nvcuda.dll`) plus multi-threaded CPU & Eigen SIMD fallback.
- **FFmpeg Media Export**:
  - Exports PNG/BMP/JPG images and H.264 MP4 videos via `ffmpeg` when available on `PATH`, with built-in Windows Media Foundation / `stb_image_write` fallback.

## Modular Architecture
- `openmat_backend` (`backend/`): Dynamic CUDA/OpenCL/DXGI detection & parallel compute kernels.
- `openmat_core` (`core/`): Column-major `Array`/`Value` engine, implicit expansion, parser, regex, and session persistence.
- `omat` (`cli/`): Standalone interactive CLI & script runner.
- `ide/` (`openmat_ide_common`, `openmat_ide_editor`, `openmat_ide_terminal`, `openmat_ide_media`, `openmat_ide_plot2d`, `openmat_ide_plot3d`, `openmat_ide_settings`, `openmat_ide`): Independently compiled IDE subsystems.

## Building & Testing (Windows MSVC / Ninja)
```powershell
scripts\build.bat
```
All 30 unit and GUI tests run automatically via `ctest`.

## License & AI Disclosure
OpenMat is licensed under the **GNU General Public License v3.0 (GPL-3.0)** — ensuring OpenMat and all derivative versions remain free and open source. See [LICENSE](LICENSE), [CONTRIBUTING.md](CONTRIBUTING.md), and [AI_DISCLOSURE.md](AI_DISCLOSURE.md).
