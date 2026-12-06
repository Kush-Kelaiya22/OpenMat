# Changelog

## v0.2.1 (2026-12-07)
- **GitHub Pages & Releases**: Added `docs/` GitHub Pages documentation site, automated Windows x64 binary release packaging workflow (`.github/workflows/release.yml`), and `OpenMat-v0.2.1-windows-x64.zip` + `SHA256SUMS.txt`.
- **AI Disclosure**: Prominent AI assistance disclosure on GitHub Pages, `README.md`, and `AI_DISCLOSURE.md`.

## v0.2.0 (2026-12-07)
- **UI & Navigation**: Fixed main dockspace and 3D figure scroll-wheel movement; added MATLAB-style tabbed toolstrip ribbon (`HOME`, `PLOTS`, `EQUATIONS`), dedicated status bar, and interactive `Function Browser (doc)` with regex search.
- **Equations & Persistence**: Added `@(x) ...` and `f(x) = ...` equation storage, `fplot`, `fsurf`, `save`/`load` (`.omat`), and plot metadata commands (`title`, `xlabel`, `ylabel`, `zlabel`, `grid`, `axis`).
- **Math & Regex**: Added `regexp`, `regexpi`, `regexprep`, MATLAB implicit expansion, `outer`, `kron`, `diag`, `trace`, `eig`, `svd`, `std`, `var`, `median`, `sort`, `tic`/`toc`, and trig/string helpers.
- **Parallel & GPU Compute**: Added dynamic `OpenCL.dll` GPU kernels + multi-threaded CPU parallel `matmul`, elementwise multiplication, and dot product.
- **Media Export**: Added `ffmpeg` pipe integration for image and H.264 MP4 video export with Media Foundation / `stb_image_write` fallback.
- **Modularity & Licensing**: Split `ide/` into independent `openmat_ide_media`, `openmat_ide_plot2d`, and `openmat_ide_plot3d` targets; added GPL-3.0 `LICENSE`, `README.md`, `AI_DISCLOSURE.md`, and `CONTRIBUTING.md`.

## v0.1.0 (2026-11-08)
- Initial OpenMat C++20 core, Eigen linear algebra, Dear ImGui/ImPlot IDE, 2D/3D plots, and vector rotation demos.
