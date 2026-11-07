# OpenMat — Detailed Step-by-Step Task Plan

> [!NOTE]
> This is a planning document only. **No code gets written until you approve it.** It adds detail to the high-level roadmap in [matlab_clone_plan.md](matlab_clone_plan.md).
> Every task has: **ID · Steps · Output · Acceptance check · Depends on**. Do tasks strictly in ID order unless they're marked ⇄ (can run in parallel).

**Detected environment:** MSVC (VS 2026), CMake 3.29, CUDA 13.4, Git. vcpkg is not installed, so the plan uses CMake FetchContent instead.

---

## Milestone overview

```mermaid
flowchart LR
    M0["M0 Foundation<br/>P0"] --> M1["M1 Calculator<br/>P1-P5"] --> M2["M2 IDE<br/>P6"] --> M3["M3 Plots<br/>P7"] --> M4["M4 Full Language<br/>P8"] --> M5["M5 GPU<br/>P9"] --> M6["M6 Toolboxes<br/>P10"] --> M7["v1.0<br/>P11"]
```

---

## PHASE 0 — Foundation & Tooling

| ID | Task | Steps | Output | Acceptance check | Depends |
|---|---|---|---|---|---|
| 0.1 | Decide name, license, branding | Confirm "OpenMat" (or another name); choose MIT/GPL-3; write a short "not affiliated with MathWorks" notice | `LICENSE`, `NOTICE.md` | Files exist | — |
| 0.2 | Repo init | `git init`, `.gitignore`, `.clang-format`, `.editorconfig`, `README.md` | Clean repo | `git status` clean after first commit | 0.1 |
| 0.3 | Folder skeleton | Create `core/ backend/ graphics/ ide/ cli/ stdlib/ tests/ docs/ cmake/ third_party/` | Directory tree | Matches the layout in the main plan | 0.2 |
| 0.4 | Root CMake | Set C++20, warnings-as-errors option, and options `OPENMAT_CUDA`, `OPENMAT_BUILD_IDE`, `OPENMAT_BUILD_TESTS` | `CMakeLists.txt` | `cmake -S . -B build` configures | 0.3 |
| 0.5 | Dependency script | Add FetchContent for Eigen, GLFW, ImGui (docking), ImPlot, GoogleTest, and later FFTW/matio. Pin exact versions | `cmake/Dependencies.cmake` | Fresh configure downloads and builds all deps | 0.4 |
| 0.6 | Presets | `msvc-debug`, `msvc-release`, `cuda-release`, `linux-gcc` | `CMakePresets.json` | `cmake --preset msvc-debug` works | 0.5 |
| 0.7 | Stub targets | Empty `openmat_core`, `openmat_backend`, `omat` (CLI), `openmat_ide`, `openmat_tests` | Builds | All 5 targets compile | 0.6 |
| 0.8 | Smoke window | GLFW + ImGui docking window that opens and closes cleanly | `openmat_ide.exe` | Window shows at 60 FPS, no leaks | 0.7 |
| 0.9 | CI | GitHub Actions matrix on Windows-MSVC and Ubuntu-GCC: build + ctest | `.github/workflows/ci.yml` | CI turns green | 0.7 |
| 0.10 | Coding standards doc | Naming, error handling (exceptions in core, none across the C API), ownership rules | `docs/CONTRIBUTING.md` | Reviewed | 0.2 |

**Phase 0 exit gate:** CI is green, the IDE window opens, and `ctest` runs (even with zero real tests).

---

## PHASE 1 — Value & Array System (`core/value`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 1.1 | Design doc | Write down memory layout, COW, class IDs, complex storage (split or interleaved: **pick interleaved**), and N-D shape rules | `docs/design/value.md` | Approved | P0 |
| 1.2 | `ClassID` + `Dims` | Enum for double, single, int8–uint64, logical, char, cell, struct, function_handle, string. `Dims` = small-vector, trailing singletons trimmed (min 2-D) | `dims.hpp` | Tests: `[3 1 1]→[3 1]`, numel | 1.1 |
| 1.3 | `Buffer` | Refcounted, aligned (64 B) raw storage with a device tag (`CPU`/`CUDA`) | `buffer.hpp` | Alloc/free tests, ASan clean | 1.2 |
| 1.4 | `Array` | Typed view over a Buffer, column-major, `isComplex`, copy-on-write `mutableData()` | `array.hpp/.cpp` | Copying doesn't duplicate memory; writing to a copy does | 1.3 |
| 1.5 | Cell & Struct | `CellArray` = Array of `Value`; `StructArray` = ordered field names + Cell per field | `cell.hpp`, `struct.hpp` | `s(2).a = 5` grows the struct array correctly | 1.4 |
| 1.6 | `Value` wrapper | Tagged type covering Array/Cell/Struct/FuncHandle/String. Cheap to copy | `value.hpp` | `sizeof(Value) ≤ 32` | 1.5 |
| 1.7 | Type promotion table | MATLAB rules: double⊕intN→intN (saturating, round half away), single⊕double→single, logical/char→double | `promote.cpp` | Table test covering every pair | 1.6 |
| 1.8 | Implicit expansion | Shape compatibility check plus a strided iterator for broadcasting | `broadcast.hpp` | `[3x1] + [1x4] → [3x4]`; error message matches MATLAB's wording | 1.4 |
| 1.9 | Index math | Linear↔subscript conversion, `end` resolution, colon ranges with no allocation | `index.hpp` | 100+ unit tests | 1.4 |
| 1.10 | Errors | `MException`-style class with identifier `OpenMat:dimMismatch` etc. and a message | `error.hpp` | Used by every function above | 1.1 |

**Exit gate:** ≥150 unit tests pass and ASan/UBSan are clean.

---

## PHASE 2 — Lexer & Parser (`core/syntax`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 2.1 | Grammar spec | Write an EBNF of the MATLAB subset, operator precedence table, and command-syntax rules | `docs/design/grammar.md` | Approved | P1 |
| 2.2 | Token set | Ident, Number (int/float/imag/hex `0x`), String `'..'`, DQString `".."`, all operators, keywords, Newline, Comma, Semicolon, EOF | `token.hpp` | — | 2.1 |
| 2.3 | Core lexer | Hand-written scanner that tracks line/col | `lexer.cpp` | Lexes basic expressions | 2.2 |
| 2.4 | Transpose vs string rule | `'` means transpose if the previous token is ident/`)`/`]`/`}`/number/`'`/`.'` with no whitespace; otherwise it starts a string | lexer | 30 edge-case tests | 2.3 |
| 2.5 | Matrix context | Inside `[]`/`{}`: whitespace separates elements and newline separates rows. Handle `[1 -2]` vs `[1 - 2]` vs `[a' b']` | lexer | 40 edge-case tests | 2.3 |
| 2.6 | Comments & continuation | `%`, `#`(no), `%{ ... %}` blocks, `...` line continuation, `%%` section markers (kept for the editor) | lexer | Tests | 2.3 |
| 2.7 | Command syntax | `hold on`, `format long`, `clear all x`, which become calls with char arguments | lexer/parser | Tests | 2.3 |
| 2.8 | AST definitions | Node types for Expr (Num, Str, Id, Binary, Unary, Postfix, Index `()`/`{}`/`.`, DynField `.(x)`, Matrix, Cell, Colon, End, AnonFn, FuncHandle) and Stmt (Expr, Assign, MultiAssign, If, For, While, Switch, Try, Break, Continue, Return, Global, Persistent, Function) | `ast.hpp` | — | 2.1 |
| 2.9 | Expression parser | Pratt parser with MATLAB precedence (12 levels) | `parser.cpp` | `-2^2 == -4`, `2^-1`, `a.^b'` | 2.8 |
| 2.10 | Statement parser | All statements, output suppression with `;`, `end` vs `endfunction` | parser | Tests | 2.9 |
| 2.11 | Function files | Script vs function file detection, local functions, nested functions | parser | Tests | 2.10 |
| 2.12 | Diagnostics | Error recovery (sync on newline), messages like "Parse error at line 3, col 7: ..." | parser | Reports multiple errors per file | 2.10 |
| 2.13 | AST printer | Turns the AST back into source for golden tests | `ast_print.cpp` | parse→print→parse gives the same tree | 2.10 |
| 2.14 | Corpus test | Collect 100+ open-source `.m` files (Octave forge, GitHub, MIT/BSD-licensed) in `tests/corpus/` | Corpus | 100% parse success | 2.13 |

**Exit gate:** corpus parses 100% and fuzzing for 1 hour gives no crashes.

---

## PHASE 3 — Interpreter (`core/interp`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 3.1 | Context & scopes | `Workspace` (name→Value map), call stack of frames, base workspace, global table, persistent storage per function | `context.hpp` | Tests | P2 |
| 3.2 | Expression evaluation | Literals, operators dispatched to builtins (`plus`, `mtimes`, ...) | `eval_expr.cpp` | `1+2*3` → 7 | 3.1 |
| 3.3 | Display | Auto-display `x = ...` when there's no `;`, with MATLAB's formatting (`format short/long`, column wrapping, `ans`) | `display.cpp` | Output matches Octave/MATLAB text for 50 cases | 3.2 |
| 3.4 | Indexing (read) | `()` with subscripts, linear, logical, colon, `end`; `{}` producing a cs-list; `.field`; chains like `a.b{2}(3)` | `index_read.cpp` | 80 tests | 3.2 |
| 3.5 | Indexing (write) | Assignment with auto-grow and zero fill, deletion `x(i)=[]`, creating structs/cells on first assignment | `index_write.cpp` | 80 tests | 3.4 |
| 3.6 | Control flow | if/for (over columns!)/while/switch (numeric + string + cell cases)/break/continue/return | `eval_stmt.cpp` | Tests | 3.2 |
| 3.7 | Functions | Call user functions, `nargin/nargout`, `varargin/varargout`, multiple returns, early return | `call.cpp` | Recursive fib(20) is correct | 3.6 |
| 3.8 | Name resolution | Order: variable → nested/local → private → class method → path → builtin. Cache keyed by file mtime | `resolver.cpp` | Shadowing tests | 3.7 |
| 3.9 | Path system | `addpath rmpath path which exist cd pwd`, auto-reload when a file changes | `path.cpp` | Tests | 3.8 |
| 3.10 | Handles | `@name`, `@(x) expr` capturing variables by value, `feval`, `func2str/str2func` | `funchandle.cpp` | Closure tests | 3.7 |
| 3.11 | Errors | `error(id,fmt,...)`, `try/catch ME`, `ME.message/identifier/stack`, `rethrow`, `warning` with on/off state | `errors.cpp` | Tests | 3.6 |
| 3.12 | Interrupt | Atomic cancel flag checked inside loops and long builtins | — | Ctrl+C stops `while true, end` | 3.6 |
| 3.13 | Script test harness | Runs `tests/scripts/*.m`, compares stdout to `*.expected` | `tests/run_scripts` | Harness itself works | 3.3 |

**Exit gate:** 200 script tests pass.

---

## PHASE 4 — Builtin Library, Round 1 (`core/builtins`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 4.1 | Registry | `REGISTER_BUILTIN("name", fn, minIn, maxIn)` macro, plus a help string slot | `registry.hpp` | Lookup is O(1) | P3 |
| 4.2 | Operators | plus minus times rdivide ldivide power mtimes mrdivide mldivide uminus not eq ne lt le gt ge and or xor transpose ctranspose colon | `ops.cpp` | Full type × shape matrix tests | 4.1 |
| 4.3 | Constructors | zeros ones eye rand randn randi linspace logspace repmat reshape cat horzcat vertcat diag magic true false NaN Inf pi eps | `construct.cpp` | Tests | 4.1 |
| 4.4 | Elementwise math | sin cos tan asin acos atan atan2 sinh cosh tanh exp log log2 log10 sqrt abs sign floor ceil round fix mod rem real imag conj angle hypot | `elemwise.cpp` | Values match within 1 ulp | 4.1 |
| 4.5 | Reductions | sum prod mean max min cumsum cumprod any all sort find unique diff `dim` argument, `'omitnan'` | `reduce.cpp` | Tests | 4.1 |
| 4.6 | Linear algebra | inv det rank trace eig svd lu qr chol norm pinv null orth kron cross dot, plus `\` choosing an algorithm by matrix structure (triangular/SPD/square/rect) | `linalg.cpp` (Eigen) | Residual < 1e-12 | 4.2 |
| 4.7 | Type/query | size numel length ndims class isa isempty isnumeric ischar iscell isstruct islogical isreal double single int*/uint* logical char cast | `types.cpp` | Tests | 4.1 |
| 4.8 | Strings | num2str str2num str2double sprintf fprintf disp strcat strsplit strjoin strrep strtrim upper lower strcmp strcmpi contains regexp regexprep | `strings.cpp` | sprintf matches C semantics + MATLAB vectorization | 4.1 |
| 4.9 | Cell/struct | cell struct fieldnames isfield rmfield setfield getfield cellfun arrayfun structfun num2cell cell2mat | `cellstruct.cpp` | `UniformOutput` works | 4.1 |
| 4.10 | Workspace/sys | who whos clear clc tic toc clock datestr exist isvarname input keyboard pause | `sys.cpp` | Tests | 4.1 |
| 4.11 | Octave diff tool | Script runs the same `.m` file in Octave and OpenMat and diffs the numbers | `tools/octave_diff.py` | Reports mismatches | 4.2 |
| 4.12 | Benchmarks | Microbenchmarks for ops vs Octave/NumPy | `bench/` | Within 2× of NumPy | 4.6 |

**Exit gate:** ~250 builtins, Octave diff tool reports 0 mismatches on the suite.

---

## PHASE 5 — CLI REPL (`cli/`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 5.1 | REPL loop | `>> ` prompt, multi-line input (continue until blocks close) | `omat.exe` | `for` blocks typed over several lines work | P4 |
| 5.2 | Line editing | replxx: history file, ↑/↓, Tab completion of vars/functions | — | — | 5.1 |
| 5.3 | Batch mode | `omat script.m`, `omat -r "cmd"`, `-batch`, exit codes | — | CI uses it | 5.1 |
| 5.4 | Startup | `startup.m`, the `OPENMAT_PATH` environment variable, `--version`, `--help` | — | — | 5.1 |

**Exit gate (Milestone M1 "Calculator"):** a student can use the CLI for homework-style numeric scripts.

---

## PHASE 6 — Desktop IDE (`ide/`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 6.1 | Threading model | Interpreter on a worker thread; command queue in, event queue out (output text, workspace changed, figure changed). UI only reads snapshots | `engine_thread.cpp` | UI stays at 60 FPS during `pause(10)` | P5 |
| 6.2 | Dock layout | Default MATLAB-like layout (Folder \| Editor / Cmd \| Workspace / History), saved/restored, "Reset Layout" | `layout.cpp` | — | 6.1 |
| 6.3 | Toolstrip | HOME / PLOTS / APPS / EDITOR tabs with icon buttons (own icons, e.g. Lucide/Material, under a permissive license) | `toolstrip.cpp` | — | 6.2 |
| 6.4 | Command Window | Scrollback with virtualization, error coloring, clickable `file:line` links, ↑/↓ history, Tab completion, `clc`, busy indicator | `cmdwin.cpp` | 1M lines without lag | 6.1 |
| 6.5 | Workspace browser | Sortable Name/Value/Size/Class table, right-click (delete, rename, plot), double-click → Variable Editor | `workspace.cpp` | Updates after each command | 6.1 |
| 6.6 | Variable Editor | Virtualized spreadsheet grid, editable cells write back to the engine, struct/cell drill-down | `vareditor.cpp` | 10k×10k matrix scrolls smoothly | 6.5 |
| 6.7 | Current Folder | Tree + address bar, file icons, double-click opens `.m` / loads `.mat`, right-click new/rename/delete | `folder.cpp` | — | 6.2 |
| 6.8 | Code editor | Integrate ImGuiColorTextEdit: MATLAB highlighting, line numbers, tabs, dirty markers, undo/redo, find/replace, go-to-line, comment toggle (Ctrl+R/T), auto-indent, bracket match | `editor.cpp` | Edits a 10k-line file smoothly | 6.2 |
| 6.9 | Run integration | F5 Run, Ctrl+Enter Run Section (`%%`), Run Selection (F9), save-before-run | — | — | 6.8 |
| 6.10 | Live linting | Run the parser in the background and draw squiggles under errors | — | — | 6.8 |
| 6.11 | Debugger core | Breakpoint table in the engine, pause/resume, step in/over/out, `dbstop dbcont dbquit dbstack` | `debugger.cpp` | — | 6.1 |
| 6.12 | Debugger UI | Click the gutter to set breakpoints, current-line arrow, call stack dropdown, workspace switches to the selected frame, hover shows the value | — | Debug a recursive fn | 6.11 |
| 6.13 | Command History | Grouped by session, double-click re-runs, drag into the editor | `history.cpp` | Persists | 6.4 |
| 6.14 | Preferences | Fonts, theme (light/dark), keybindings, default folder. Stored as JSON | `prefs.cpp` | — | 6.2 |
| 6.15 | High-DPI & fonts | Embed an open font (JetBrains Mono / Inter), DPI scaling | — | Sharp text at 150% scaling | 6.2 |

**Exit gate (M2):** you can write, run, and debug a multi-file project entirely in the IDE.

---

## PHASE 7 — Graphics Engine (`graphics/`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 7.1 | Object model | Root → Figure → Axes → {Line, Scatter, Surface, Patch, Image, Text, Legend, Colorbar}, a property system with defaults, `gcf/gca/gco/get/set/delete/findobj` | `hg/*.cpp` | `h=plot(..); set(h,'Color','r')` works | P6 |
| 7.2 | Thread bridge | Engine changes the model and sends a dirty event; UI thread renders | — | No data races (TSan) | 7.1 |
| 7.3 | Renderer base | OpenGL 4.3: FBO per figure, MSAA, shader manager, text via a font atlas | `render/` | — | 7.1 |
| 7.4 | 2D axes | Tick generation ("nice numbers"), grids, labels, title, log scales, datetime axis (later) | — | Ticks match MATLAB's style | 7.3 |
| 7.5 | 2D plot types | plot (LineSpec parsing `'r--o'`), scatter, bar/barh, histogram, stairs, stem, area, errorbar, fill, pie | — | Visual golden-image tests | 7.4 |
| 7.6 | Layout | subplot, tiledlayout/nexttile, hold on/off, figure(n), clf, close | — | — | 7.5 |
| 7.7 | Annotations | legend, text, annotation, colorbar, xlim/ylim/axis equal/tight | — | — | 7.5 |
| 7.8 | 3D | plot3, surf, mesh, contour/contourf, quiver, view(az,el), lighting, shading flat/interp, rotate3d camera | — | — | 7.4 |
| 7.9 | Images | image, imagesc, imshow, colormap (parula-like, jet, hot, gray, viridis), clim/caxis | — | — | 7.3 |
| 7.10 | Interaction | Zoom/pan/rotate tools, data cursor tooltips, figure toolbar | — | — | 7.5 |
| 7.11 | Export | `saveas/exportgraphics/print` to PNG; SVG/PDF via a vector path | — | — | 7.5 |
| 7.12 | Performance | 10M-point lines with min/max decimation, instanced markers | — | 60 FPS pan | 7.5 |
| 7.13 | Headless mode | Offscreen rendering when running in the CLI (`omat -batch` + `saveas`) | — | Works in CI | 7.11 |

**Exit gate (M3):** golden-image tests for 40 standard plot scripts.

---

## PHASE 8 — Full Language & I/O

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 8.1 | `string` class | `"abc"` arrays, `+` concatenation, `strings`, `string()`, missing values | — | Tests | P3 |
| 8.2 | Eval family | eval, evalin, assignin, evalc, inputname | — | — | P3 |
| 8.3 | File I/O | fopen fclose fread fwrite fprintf fscanf fgetl fgets textscan feof frewind | — | — | P4 |
| 8.4 | Data files | load/save `.mat` (matio, v5 + v7.3), readmatrix writematrix readtable(basic) csvread dlmwrite, jsonencode/jsondecode | — | Round-trip a MATLAB-made `.mat` file | 8.3 |
| 8.5 | classdef | properties (with attributes/defaults/validation), methods, constructors, static, handle vs value, inheritance, operator overloading, `events/listeners` | `oop/` | 50 OOP tests | P3 |
| 8.6 | Packages | `+pkg` folders, `import`, `private/` | — | — | 3.9 |
| 8.7 | Bytecode compiler | Lower the AST to a register bytecode, constant folding, type-specialised scalar fast paths | `vm/` | Loop benchmark 10× faster than the tree-walker | P3 |
| 8.8 | Datetime/table (basic) | datetime, duration, table, with display and indexing | — | — | 8.5 |

---

## PHASE 9 — CUDA GPU Backend (`backend/cuda`)

| ID | Task | Steps | Output | Acceptance | Depends |
|---|---|---|---|---|---|
| 9.1 | Backend interface | Abstract ops: alloc/free/copy, elementwise(unary/binary), reduce, gemm, solve, fft, rng | `backend.hpp` | CPU implements all | P4 |
| 9.2 | Build wiring | `OPENMAT_CUDA=ON` adds CUDA language and links cudart/cublas/cusolver/cufft/curand. Runtime check for whether a device exists | CMake | Builds with and without CUDA | 9.1 |
| 9.3 | Device memory | Caching pool allocator (like PyTorch's), streams, async copies | `cuda_alloc.cu` | No leaks under compute-sanitizer | 9.2 |
| 9.4 | gpuArray API | gpuArray, gather, gpuDevice, reset, wait, `isgpuarray`, `existsOnGPU`, `classUnderlying` | builtins | — | 9.3 |
| 9.5 | Dispatch | Builtins check each input's device tag and run on the GPU if any input lives there. Mixed scalars get promoted | — | `gpuArray(A)+1` stays on the GPU | 9.4 |
| 9.6 | Elementwise kernels | Templated grid-stride kernels for all ops in 4.2/4.4, supporting broadcasting | `elemwise.cu` | Results match CPU within tolerance | 9.5 |
| 9.7 | Reductions | sum/prod/max/min/mean/any/all along any dimension (CUB) | `reduce.cu` | — | 9.5 |
| 9.8 | BLAS/LAPACK | cuBLAS gemm/gemv; cuSOLVER getrf/potrf/geqrf/gesvd/syevd for `\ inv det eig svd chol qr lu` | `linalg.cu` | — | 9.5 |
| 9.9 | FFT & RNG | cuFFT (fft/ifft/fft2/fftn), cuRAND (rand/randn with `'gpuArray'`) | — | — | 9.5 |
| 9.10 | arrayfun on GPU | Compile simple scalar anonymous functions into a fused kernel (via NVRTC) | `fusion/` | `arrayfun(@(x)x^2+1, G)` runs on the GPU | 9.6, 8.7 |
| 9.11 | Fallback & UX | If there's no device: warning plus CPU fallback; show `gpuDevice` info in the IDE status bar | — | Works on a laptop without an NVIDIA GPU | 9.4 |
| 9.12 | Benchmarks | matmul 4096², FFT 2²⁴, elementwise 1e8, solve 4096 — CPU vs GPU report | `bench/gpu` | GPU ≥5× on matmul | 9.8 |
| 9.13 | (Optional) portable compute | Vulkan/OpenCL backend for AMD/Intel GPUs behind the same interface | — | — | 9.1 |

**Exit gate (M5):** GPU test suite passes and the benchmark report is published.

---

## PHASE 10 — Toolbox Equivalents (mostly `.m` in `stdlib/`)

| ID | Area | Functions (priority order) | Depends |
|---|---|---|---|
| 10.1 | Numerical | interp1 interp2 polyfit polyval roots trapz cumtrapz integral fzero fminsearch fminbnd ode45 ode23 ode15s meshgrid ndgrid | P4 |
| 10.2 | Signal | fft ifft fftshift conv deconv filter filtfilt freqz butter cheby1 window functions spectrogram xcorr | 10.1 |
| 10.3 | Statistics | std var median mode prctile histcounts corrcoef cov normpdf normcdf randperm | P4 |
| 10.4 | Sparse | sparse full nnz spones speye, sparse `\` (Eigen SparseLU/CHOLMOD), cuSPARSE on the GPU | P4, P9 |
| 10.5 | Image | imread imwrite imresize rgb2gray im2double conv2 imfilter edge | P7 |
| 10.6 | Optimization | linprog quadprog fmincon (via an open solver like HiGHS/IPOPT) | 10.1 |
| 10.7 | Symbolic (optional) | syms, diff, int, simplify, solve via SymEngine | P8 |
| 10.8 | Native extension API | MEX-like C ABI: `omxCreateDoubleMatrix`, `omxGetPr`, ... plus a `mex` build command | P4 |

---

## PHASE 11 — Documentation, Packaging & Release

| ID | Task | Acceptance |
|---|---|---|
| 11.1 | `help name` / `doc name` reading H1 comments plus a built-in HTML doc browser panel | Works for all builtins |
| 11.2 | Docs website (MkDocs): getting started, MATLAB→OpenMat differences table | Published |
| 11.3 | Windows installer (WiX/NSIS), file associations for `.m`/`.mat` | Installs/uninstalls cleanly |
| 11.4 | Linux AppImage, macOS `.dmg` (Metal is unavailable, so use GL 4.1 or a later Vulkan path) | Runs on clean VMs |
| 11.5 | Performance budget: cold start < 300 ms, idle RAM < 100 MB, installer < 60 MB (without CUDA) | Measured in CI |
| 11.6 | Crash reporter + telemetry opt-in only | — |
| 11.7 | v1.0 release notes + compatibility matrix | Tagged release |

---

## Cross-cutting tasks (ongoing from Phase 1)

- [ ] **Testing:** unit (GTest) + script golden tests + Octave diff + image golden tests + fuzzing (libFuzzer on the lexer/parser)
- [ ] **Sanitizers:** ASan/UBSan nightly; TSan once threading lands (P6)
- [ ] **Performance tracking:** benchmark dashboard per commit
- [ ] **Compatibility tracker:** `docs/compat.md` listing each MATLAB function as ✅ / 🟡 / ❌
- [ ] **Legal hygiene:** clean-room implementation based only on public behavior; no MathWorks docs copied

---

## Definition of "proper clone" (v1.0 acceptance)

1. Runs ≥90% of a test corpus of typical university course scripts (signals, controls, numerical methods, linear algebra labs) without changes.
2. IDE has all 6 core panels plus figures and a debugger.
3. Output text and plots look close to MATLAB's (checked visually).
4. `gpuArray` workflows run on NVIDIA GPUs and fall back gracefully without one.
5. Starts in under 0.3 s and uses under 100 MB RAM at idle.

---

## Next action after approval
Start **Task 0.1 → 0.10** (Phase 0 only), then stop for your review before Phase 1.

