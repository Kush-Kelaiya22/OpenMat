# OpenMat — A Lightweight MATLAB Alternative (C++ / OpenGL / CUDA)

> [!NOTE]
> Working name: **OpenMat**. Goal: MATLAB-compatible language + desktop IDE, written in C++20, with an optional CUDA backend. Workspace: `K:\MPLab`.

> [!IMPORTANT]
> "Clone" means **language/behavior compatibility**, not copying MathWorks code, icons, docs, or trademarks. Use your own name and branding. GNU Octave is the existing open-source reference. Use it to check results.

---

## 1. Tech Stack Decisions

| Layer | Choice | Why |
|---|---|---|
| Language | C++20 | Speed, templates, `std::span`, concepts |
| Build | CMake ≥ 3.25 + vcpkg | Works on Windows/Linux/macOS, handles dependencies |
| Window/Input | **GLFW** (not SDL2) | Lighter. Dear ImGui backend is mature |
| UI | **Dear ImGui (docking branch)** + ImPlot | Fast way to get MATLAB-style dockable panels |
| Rendering | OpenGL 4.3 core (glad) | 2D/3D plots |
| Text editor | ImGuiColorTextEdit (fork) | Syntax highlighting |
| Linear algebra | **Eigen** (header-only) + OpenBLAS/LAPACKE | Proven, fast |
| FFT | FFTW3 or pocketfft | |
| GPU (optional) | CUDA 12 + cuBLAS/cuFFT/cuSOLVER/Thrust | Behind `-DOPENMAT_CUDA=ON` |
| File I/O | matio (.mat), stb_image, nlohmann/json | |
| Tests | GoogleTest + `.m` script regression tests | |

---

## 2. Architecture

```mermaid
flowchart TD
    UI["IDE (ImGui + GLFW)"] --> Session
    CLI["omat CLI / REPL"] --> Session
    Session["Session / Workspace"] --> Interp
    subgraph Core["libopenmat-core"]
        Lexer --> Parser --> AST --> Sema["Semantic pass"] --> Interp["Tree-walking Interpreter"]
        Interp --> Builtins["Builtin Function Registry"]
        Builtins --> Array["Value / Array types"]
    end
    Array --> CPU["CPU backend (Eigen/BLAS)"]
    Array --> GPU["CUDA backend (optional)"]
    Builtins --> Plot["Plot engine (figure model)"]
    Plot --> Render["OpenGL renderer"]
```

### Repo layout
```
K:\MPLab
├─ CMakeLists.txt, vcpkg.json, CMakePresets.json
├─ core/        lexer, parser, ast, interp, value, builtins
├─ backend/     cpu/, cuda/ (optional)
├─ graphics/    figure model, renderer, colormaps
├─ ide/         main window, panels, editor
├─ cli/         headless REPL (omat.exe)
├─ stdlib/      functions written in .m
├─ tests/       unit/, scripts/*.m + expected outputs
└─ docs/
```

> [!TIP]
> Keep `core` **completely free of UI code**. The CLI and the IDE both link it, so you can test the language without opening a window.

---

## 3. Phased Roadmap (do these in order)

```mermaid
flowchart LR
    P0[P0 Setup] --> P1[P1 Value types] --> P2[P2 Lexer+Parser] --> P3[P3 Interpreter] --> P4[P4 Builtins]
    P4 --> P5[P5 CLI REPL] --> P6[P6 IDE shell] --> P7[P7 Plotting] --> P8[P8 Advanced lang]
    P8 --> P9[P9 CUDA] --> P10[P10 Toolboxes] --> P11[P11 Polish/Release]
```

---

### Phase 0 — Project setup (1 week)
- [ ] Create a git repo with `.gitignore` and `.clang-format`, and choose a license (MIT or GPL-3)
- [ ] Root `CMakeLists.txt` with targets `openmat_core`, `openmat_cli`, `openmat_ide`, `openmat_tests`
- [ ] `vcpkg.json`: eigen3, glfw3, glad, imgui[docking,glfw-binding,opengl3-binding], implot, fftw3, openblas, gtest, matio
- [ ] `CMakePresets.json`: `msvc-debug`, `msvc-release`, `cuda-release`
- [ ] Option `OPENMAT_CUDA` (default OFF) that runs `enable_language(CUDA)`
- [ ] GitHub Actions CI on Windows and Linux: build + run tests
- **Done when:** an empty GLFW+ImGui window opens and `ctest` passes.

### Phase 1 — Core value system (2 weeks)
In MATLAB everything is an array, so the `Value` type has to be right before anything else.
- [ ] `enum class ClassID { Double, Single, Int8..UInt64, Logical, Char, Cell, Struct, FunctionHandle, String }`
- [ ] `Array`: shape (N-D `std::vector<size_t>`), **column-major** storage, real/complex flag
- [ ] Copy-on-write via `std::shared_ptr` buffer + refcount (this gives MATLAB value semantics)
- [ ] `Value` = `std::variant` or tagged class holding an Array, Cell, Struct, or FuncHandle
- [ ] Type promotion rules (e.g. `int8 + double → int8`, saturating integer math)
- [ ] Broadcasting (implicit expansion, R2016b+ rules)
- [ ] Unit tests for construction, indexing math, and promotion
- **Done when:** `Array a = Array::zeros({3,4}); a(2,3)=5;` works in C++ tests.

### Phase 2 — Lexer & parser (3 weeks)
- [ ] Tokens: numbers (incl. `1e3`, `3i`), strings `'..'` and `".."`, the transpose `'` vs string ambiguity, `...` continuation, `%` / `%{ %}` comments
- [ ] Matrix literal context: whitespace/newline act as separators inside `[]` and `{}` (the hardest lexing case)
- [ ] Command syntax: `hold on`, `format long`
- [ ] Recursive-descent / Pratt parser with MATLAB operator precedence (`'`, `.^`, unary, `.*`, `:`, comparisons, `&`, `|`, `&&`, `||`)
- [ ] Statements: assignment, multi-assign `[a,b]=f()`, `if/elseif/else`, `for`, `while`, `switch`, `try/catch`, `break/continue/return`, `function`, `end` in indices
- [ ] AST nodes with source locations, and error messages that show line:col
- [ ] Golden tests: parse → pretty-print → compare
- **Done when:** the parser handles 100+ real-world `.m` files without errors.

### Phase 3 — Interpreter (3 weeks)
- [ ] Tree-walking evaluator over the AST
- [ ] Scopes: base workspace, function workspace, `global`, `persistent`
- [ ] Indexing: `()`, `{}`, `.field`, logical indexing, linear indexing, `end`, `:`, deletion `a(2)=[]`, auto-grow on assignment
- [ ] Function resolution order: variable → subfunction → private → path `.m` file → builtin
- [ ] `nargin/nargout/varargin/varargout`
- [ ] Anonymous functions `@(x) x.^2` with captured variables
- [ ] Error objects, `error()`, `try/catch ME`
- [ ] Ctrl+C interrupt flag
- **Done when:** recursive fibonacci, loops, and struct/cell scripts run correctly.

### Phase 4 — Builtin library, round 1 (4 weeks)
Register functions as `using Builtin = std::vector<Value>(*)(Context&, std::span<Value>, int nargout);`
- [ ] Construction: `zeros ones eye rand randn linspace colon repmat reshape cat horzcat vertcat`
- [ ] Elementwise math: `+ - .* ./ .^ sin cos tan exp log sqrt abs floor ceil round mod rem`
- [ ] Reductions: `sum prod mean max min cumsum any all sort find unique`
- [ ] Linear algebra (Eigen/LAPACK): `* \ / inv det rank eig svd lu qr chol norm pinv kron`
- [ ] Info: `size numel length ndims class isempty isa isfield`
- [ ] Strings: `num2str str2num sprintf fprintf disp strcat strsplit strrep regexp upper lower`
- [ ] Cell/struct: `cell struct fieldnames cellfun arrayfun isfield rmfield`
- [ ] MATLAB-style display output (`a =\n\n     1     2\n`), plus `format short/long`
- [ ] Workspace commands: `who whos clear clc tic toc exist`
- [ ] Check outputs against Octave with an automated diff script
- **Done when:** ~250 builtins pass the regression suite.

### Phase 5 — CLI REPL (1 week)
- [ ] `omat.exe` interactive prompt `>> ` with line editing (replxx/linenoise)
- [ ] `omat script.m` batch mode, `-r "cmd"`
- [ ] `addpath`, `cd`, `pwd`, `ls`, `which`
- **Done when:** you can use it like `matlab -batch`.

### Phase 6 — IDE desktop (4 weeks)
Use the ImGui docking layout to copy MATLAB's default desktop arrangement:
- [ ] **Command Window**: input history (↑/↓), tab completion, colored errors, clickable error links
- [ ] **Workspace panel**: name / value / size / class, double-click opens the Variable Editor
- [ ] **Current Folder browser**: tree view, double-click opens `.m` files
- [ ] **Editor**: tabs, syntax highlighting, line numbers, find/replace, Run (F5), Run Section (Ctrl+Enter on `%%`)
- [ ] **Variable Editor**: spreadsheet grid of arrays
- [ ] **Command History panel**
- [ ] Toolstrip/ribbon (Home / Plots / Editor tabs)
- [ ] Run the interpreter on a **worker thread** with a thread-safe output queue so the UI never freezes
- [ ] Save the layout (`imgui.ini`), a theme (light/dark), and preferences in JSON
- [ ] Debugger: breakpoints, step in/over/out, inspect the call stack (can be a later sub-milestone)
- **Done when:** you can write, run, and debug a script entirely inside the IDE.

### Phase 7 — Graphics & plotting (5 weeks)
- [ ] Handle-graphics object model: `Figure → Axes → Line/Surface/Image/Text`, plus `gcf gca get set`
- [ ] Each figure gets its own dockable ImGui window, rendering to an FBO texture
- [ ] 2D: `plot scatter bar histogram stairs stem area errorbar` with line specs (`'r--o'`)
- [ ] Axes: `xlabel ylabel title legend grid axis xlim ylim subplot hold colorbar`
- [ ] 3D: `plot3 surf mesh contour quiver`, orbit/zoom/pan camera, depth buffer
- [ ] Images: `imshow image imagesc colormap` (parula-like, jet, gray, viridis)
- [ ] Export: `saveas`/`print` to PNG (stb_image_write) and SVG/PDF (later)
- [ ] Data cursor, zoom box, pan tools
- **Done when:** typical lab plotting scripts render the same picture as in MATLAB/Octave.

### Phase 8 — Advanced language (4 weeks)
- [ ] `string` class and `"double quoted"` semantics
- [ ] `classdef` OOP: properties, methods, handle vs value classes, events (large task; do it last)
- [ ] Packages `+pkg`, `private/` folders
- [ ] `eval feval evalin assignin`
- [ ] File I/O: `load/save` (.mat v5/v7.3 via matio), `fopen fread fwrite fgetl`, `readmatrix writematrix csvread`
- [ ] Performance: cache parsed functions, and use a **bytecode VM** or small JIT for loops (replaces the tree-walker in hot paths)

### Phase 9 — CUDA GPU backend (4 weeks)
- [ ] `Backend` interface: `alloc, free, copyH2D, copyD2H, gemm, elementwise, reduce, fft`
- [ ] `gpuArray(x)`, `gather(x)`, `gpuDevice` — same API as MATLAB
- [ ] Array buffer tagged with `Device::CPU|CUDA`. Dispatch each builtin by where its inputs live
- [ ] cuBLAS for `*`, cuSOLVER for `\ inv eig svd`, cuFFT for `fft`, Thrust/custom kernels for elementwise ops and reductions
- [ ] Kernel fusion for chained elementwise expressions (optional, big speedup)
- [ ] Graceful fallback: if there's no GPU or CUDA is off, `gpuArray` gives a warning and stays on CPU
- [ ] Benchmarks: matmul 4096², FFT 2²⁰, elementwise 10⁸ — CPU vs GPU
- [ ] Optional later: OpenCL/Vulkan compute for non-NVIDIA GPUs
- **Done when:** `A=gpuArray(rand(4096)); tic; B=A*A; wait(gpuDevice); toc` beats the CPU.

### Phase 10 — "Toolboxes" (ongoing)
Write as much as possible in `.m` inside `stdlib/` so it stays easy to maintain:
- [ ] Signal: `fft ifft conv filter filtfilt butter freqz spectrogram`
- [ ] Numerical: `ode45 ode23 fzero fminsearch integral interp1 interp2 polyfit polyval roots trapz`
- [ ] Stats: `std var median mode histcounts corrcoef normpdf`
- [ ] Image: `imread imwrite imresize rgb2gray conv2 imfilter`
- [ ] Sparse matrices (`sparse`, Eigen::SparseMatrix, cuSPARSE)
- [ ] Symbolic math (optional: integrate SymEngine)
- [ ] MEX-like C API so users can add their own native functions

### Phase 11 — Polish & release
- [ ] `help`/`doc` system that reads function header comments
- [ ] Installer (NSIS/WiX on Windows, AppImage on Linux, .dmg on macOS)
- [ ] Startup time < 300 ms and idle RAM < 100 MB (the "light" goal)
- [ ] Docs site, examples, a compatibility table, contribution guide

---

## 4. Suggested Timeline (solo developer, part-time)

| Milestone | Phases | Approx. |
|---|---|---|
| M1 "Calculator" | P0–P5 | ~3 months |
| M2 "Usable IDE" | P6–P7 | +2.5 months |
| M3 "Real scripts run" | P8 + P10 core | +2 months |
| M4 "GPU" | P9 | +1 month |
| v1.0 | P11 | +1 month |

---

## 5. Key Risks & Mitigations

> [!WARNING]
> - **The language grammar has many quirks** (`'` transpose vs string, whitespace inside `[]`, command syntax). Write lexer tests first.
> - **Scope creep:** MATLAB has 10k+ functions. Prioritize by how often they appear in real student scripts.
> - **Tree-walker speed:** loops will be slow at first. Plan the bytecode VM for Phase 8.
> - **UI thread blocking:** keep interpreter and UI threads separate from Phase 6 onward.
> - **Legal:** don't reuse MathWorks docs, icons, or the "MATLAB" name.

---

## 6. Immediate Next Steps
1. Approve the stack (GLFW + ImGui + Eigen, CUDA optional).
2. I scaffold **Phase 0** in `K:\MPLab`: CMake, vcpkg, an empty docked IDE window, the CLI stub, and the test target.
3. Then start Phase 1 (`Value`/`Array`).
