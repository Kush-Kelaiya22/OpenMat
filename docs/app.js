(function () {
  const FUNCTIONS = [
    { name: "plot", cat: "2D & 3D Visualization", sig: "plot(X, Y) | plot(X, Y1, Y2, ...)", desc: "Linear 2-D plot with cursor-anchored zoom, pan, and intersection detection." },
    { name: "fplot", cat: "2D & 3D Visualization", sig: "fplot(f, [xmin, xmax] = [-5, 5])", desc: "Sample and plot a stored @(x) equation across 400 points." },
    { name: "plot3", cat: "2D & 3D Visualization", sig: "plot3(X, Y, Z)", desc: "Plot 3-D trajectory lines and vector paths." },
    { name: "surf", cat: "2D & 3D Visualization", sig: "surf(Z)", desc: "3-D shaded surface plot with lighting and dynamic backdrop planes." },
    { name: "fsurf", cat: "2D & 3D Visualization", sig: "fsurf(g, [xmin, xmax, ymin, ymax] = [-3, 3, -3, 3])", desc: "Evaluate and plot a 2-variable @(x, y) equation as a 3-D surface." },
    { name: "title", cat: "2D & 3D Visualization", sig: "title(text) | xlabel(text) | ylabel(text) | zlabel(text)", desc: "Set figure title and axis labels on active 2-D or 3-D plot." },
    { name: "eig", cat: "Linear Algebra & Solvers", sig: "d = eig(A)", desc: "Eigenvalues of a square matrix via Eigen::EigenSolver." },
    { name: "svd", cat: "Linear Algebra & Solvers", sig: "s = svd(A)", desc: "Singular values of a matrix via Eigen::JacobiSVD." },
    { name: "inv", cat: "Linear Algebra & Solvers", sig: "Y = inv(A)", desc: "Matrix inverse using LU / QR decomposition." },
    { name: "det", cat: "Linear Algebra & Solvers", sig: "d = det(A)", desc: "Matrix determinant." },
    { name: "norm", cat: "Vector & Matrix", sig: "n = norm(v, p = 2)", desc: "Vector 1-norm, 2-norm, inf-norm, or p-norm." },
    { name: "dot", cat: "Vector & Matrix", sig: "d = dot(u, v)", desc: "Vector dot product (parallelized for large vectors)." },
    { name: "cross", cat: "Vector & Matrix", sig: "c = cross(u, v)", desc: "3-D vector cross product." },
    { name: "outer", cat: "Vector & Matrix", sig: "M = outer(u, v)", desc: "Outer product matrix u * v'." },
    { name: "kron", cat: "Vector & Matrix", sig: "K = kron(A, B)", desc: "Kronecker tensor product of two matrices." },
    { name: "linspace", cat: "Vector & Matrix", sig: "y = linspace(x1, x2, N = 100)", desc: "Generate N linearly spaced points between x1 and x2." },
    { name: "std", cat: "Math & Statistics", sig: "std(X) | var(X) | median(X) | sort(X)", desc: "Sample standard deviation, variance, median, and ascending sort." },
    { name: "regexp", cat: "Strings & Regex", sig: "idx = regexp(str, pattern)", desc: "Case-sensitive ECMAScript regex match returning 1-based indices." },
    { name: "regexpi", cat: "Strings & Regex", sig: "idx = regexpi(str, pattern)", desc: "Case-insensitive regex match returning 1-based indices." },
    { name: "regexprep", cat: "Strings & Regex", sig: "s = regexprep(str, pattern, rep)", desc: "Replace all regex matches in str with rep." },
    { name: "save", cat: "Workspace & Persistence", sig: "save(filename = 'openmat_workspace.omat')", desc: "Save workspace variables and stored equations to .omat file." },
    { name: "load", cat: "Workspace & Persistence", sig: "load(filename = 'openmat_workspace.omat')", desc: "Restore saved variables and equations from .omat file." },
    { name: "tic", cat: "System & Timing", sig: "tic; ...; toc", desc: "High-resolution stopwatch timer in seconds." },
    { name: "gpuDevice", cat: "System & Timing", sig: "gpuDevice", desc: "Inspect active OpenCL / CUDA / DXGI GPU or CPU SIMD backend." }
  ];

  const searchEl = document.getElementById("fnSearch");
  const catEl = document.getElementById("fnCategory");
  const bodyEl = document.getElementById("fnTableBody");
  const countEl = document.getElementById("fnCount");

  function renderFunctions() {
    const q = (searchEl.value || "").trim();
    const cat = catEl.value;
    let rx = null;
    if (q) {
      try { rx = new RegExp(q, "i"); } catch (_) { rx = null; }
    }
    const filtered = FUNCTIONS.filter((f) => {
      if (cat !== "All" && f.cat !== cat) return false;
      if (!q) return true;
      const hay = f.name + " " + f.sig + " " + f.desc + " " + f.cat;
      return rx ? rx.test(hay) : hay.toLowerCase().includes(q.toLowerCase());
    });
    countEl.textContent = filtered.length + " of " + FUNCTIONS.length + " shown";
    bodyEl.innerHTML = filtered.map((f) =>
      "<tr><td><code>" + f.name + "</code></td><td>" + f.cat + "</td><td><code>" + f.sig + "</code></td><td>" + f.desc + "</td></tr>"
    ).join("");
  }

  searchEl.addEventListener("input", renderFunctions);
  catEl.addEventListener("change", renderFunctions);
  renderFunctions();

  // Copy buttons
  document.querySelectorAll(".code-block").forEach((block) => {
    const btn = block.querySelector(".copy-btn");
    const code = block.querySelector("code");
    if (!btn || !code) return;
    btn.addEventListener("click", () => {
      navigator.clipboard.writeText(code.innerText).then(() => {
        btn.textContent = "Copied";
        setTimeout(() => { btn.textContent = "Copy"; }, 1200);
      });
    });
  });

  // Reader theme toggle
  const themeBtn = document.getElementById("themeToggle");
  if (themeBtn) {
    themeBtn.addEventListener("click", () => {
      const isDark = document.documentElement.classList.toggle("dark");
      themeBtn.textContent = isDark ? "Light" : "Dark";
    });
  }
})();
