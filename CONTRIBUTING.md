# Contributing to OpenMat

Thank you for your interest in contributing to **OpenMat**!

## License & Copyleft Guarantee
By contributing to this repository, you agree that your contributions will be licensed under the **GNU General Public License v3.0 (GPL-3.0)** (see [LICENSE](LICENSE)). Any modified or derivative version of OpenMat distributed to others must also remain free and open source under GPL-3.0.

## Development Workflow
1. Fork the repository and create a feature branch from `master`.
2. Keep changes modular so only affected CMake targets (`openmat_backend`, `openmat_core`, `openmat_ide_plot2d`, `openmat_ide_plot3d`, `openmat_ide_media`, etc.) need recompilation.
3. Add or update GoogleTest unit tests in `tests/`.
4. Run `scripts\build.bat` (or `cmake --build build\ninja-release && ctest --test-dir build\ninja-release --output-on-failure`) and ensure 100% of tests pass with zero `/W4` warnings.
5. Open a Pull Request describing your changes.
