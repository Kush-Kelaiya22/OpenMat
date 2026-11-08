#include "openmat/session.hpp"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"
#include <sstream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cctype>
#include <algorithm>
#include <cmath>

namespace openmat {

namespace {

std::string trim(const std::string& str) {
  size_t first = str.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  size_t last = str.find_last_not_of(" \t\r\n");
  return str.substr(first, (last - first + 1));
}

bool isIdentifier(const std::string& s) {
  if (s.empty()) return false;
  if (!std::isalpha(s[0]) && s[0] != '_') return false;
  for (size_t i = 1; i < s.size(); ++i) {
    if (!std::isalnum(s[i]) && s[i] != '_') return false;
  }
  return true;
}

// -----------------------------------------------------------------------------
// Interactive Help System with Parameter Usage, Function Catalog & Query Search
// -----------------------------------------------------------------------------
struct HelpParam {
  std::string name;
  std::string desc;
};

struct HelpEntry {
  std::string name;
  std::string category;
  std::string brief;
  std::vector<std::string> signatures;
  std::vector<HelpParam> params;
  std::string details;
  std::vector<std::string> examples;
  std::vector<std::string> seeAlso;
  std::vector<std::string> keywords;
};

const std::vector<HelpEntry>& getHelpDatabase() {
  static const std::vector<HelpEntry> db = {
    // 2D & 3D Visualization
    {
      "plot",
      "2D & 3D Visualization",
      "Linear 2-D plot with interactive canvas",
      {"plot(Y)", "plot(X, Y)", "plot(X, Y1, Y2, ...)"},
      {
        {"X", "Vector of horizontal coordinates. If omitted, defaults to 1:length(Y)."},
        {"Y", "Vector of vertical coordinates matching the length of X."},
        {"Y1, Y2, ...", "Multiple dependent curves plotted over the same X coordinates."}
      },
      "Interactive 2D Controls & Features:\n"
      "  - Mouse Wheel: Proportional zoom centered at cursor position.\n"
      "  - Shift + Wheel: Zoom X-axis only (keeps Y-bounds stationary).\n"
      "  - Ctrl + Wheel: Zoom Y-axis only (keeps X-bounds stationary).\n"
      "  - Left-Click Drag: Pan canvas smoothly in real time.\n"
      "  - Right-Click Drag: Marquee / Box Zoom into any selected subregion.\n"
      "  - Double-Click: Reset view to fit padded data bounds.\n"
      "  - Data Tips: Click any curve point or intersection to drop persistent annotation.\n"
      "  - Media Recording: One-click export to PNG, live interaction MP4, or 120-frame animation sweep.",
      {
        "x = linspace(0, 2*pi, 100); y = sin(x); plot(x, y)",
        "plot(x, sin(x), cos(x))  % Multiple curves with intersection detection"
      },
      {"plot3", "surf", "mesh", "hold", "saveas", "exportgraphics"},
      {"2d", "line", "curve", "graph", "zoom", "pan", "data tip", "intersections", "video", "mp4", "png", "record"}
    },
    {
      "plot3",
      "2D & 3D Visualization",
      "Plot trajectory lines and points in 3-D space",
      {"plot3(X, Y, Z)", "plot3(X, Y, Z1, Z2, ...)"},
      {
        {"X, Y, Z", "1-D coordinate vectors of equal length defining 3-D trajectory path."}
      },
      "Interactive 3D Controls:\n"
      "  - Left-Click Drag: Orbit camera (model rotates in direction of mouse drag).\n"
      "  - Shift + Drag / Middle-Click: Pan camera horizontally and vertically.\n"
      "  - Mouse Wheel: Smooth cursor-anchored zoom (0.15x to 10.00x).\n"
      "  - Double-Click: Reset camera azimuth, elevation, zoom, and pan.\n"
      "  - Dynamic Backdrops: 3 square planes with adaptive grid mesh and depth sorting.\n"
      "  - Video: Export 360-degree turntable orbit video to MP4.",
      {
        "t = linspace(0, 10*pi, 500); x = sin(t); y = cos(t); z = t; plot3(x, y, z)"
      },
      {"plot", "surf", "mesh", "peaks", "saveas"},
      {"3d", "trajectory", "helix", "curve", "orbit", "camera", "azimuth", "elevation", "turntable", "mp4"}
    },
    {
      "surf",
      "2D & 3D Visualization",
      "3-D shaded surface plot with Blinn-Phong lighting",
      {"surf(Z)", "surf(X, Y, Z)"},
      {
        {"Z", "2-D matrix of surface elevations / height values."},
        {"X, Y", "Optional coordinate vectors or grids matching columns and rows of Z."}
      },
      "Surface Features:\n"
      "  - Desmos-style Blinn-Phong directional shading with specular highlights.\n"
      "  - Colormaps: Parula, Jet, Viridis, Hot.\n"
      "  - Dynamic 3-Plane Backdrops: Square grid backdrops with depth sorting.\n"
      "  - 3D Data Inspection: Click any surface vertex to inspect (X, Y, Z) value.",
      {
        "surf(peaks(35))",
        "saveas('surface.mp4')  % Export 360-degree turntable video"
      },
      {"mesh", "peaks", "plot3", "saveas"},
      {"surface", "3d", "shading", "colormap", "lighting", "peaks", "specular"}
    },
    {
      "mesh",
      "2D & 3D Visualization",
      "3-D wireframe mesh plot",
      {"mesh(Z)", "mesh(X, Y, Z)"},
      {
        {"Z", "2-D matrix of surface grid elevations."}
      },
      "Creates a 3-D wireframe mesh connecting matrix elevation points.",
      {
        "mesh(peaks(25))"
      },
      {"surf", "peaks", "plot3"},
      {"mesh", "wireframe", "grid", "3d", "peaks"}
    },
    {
      "peaks",
      "2D & 3D Visualization",
      "Bivariate Gaussian test surface matrix",
      {"peaks", "peaks(N)", "Z = peaks(N)"},
      {
        {"N", "Grid dimension (scalar integer, default 35). Produces N-by-N elevation matrix."}
      },
      "Evaluates a standard bivariate test function combining multiple Gaussians. Displays surface in Figure 2.",
      {
        "peaks(40)",
        "surf(peaks)"
      },
      {"surf", "mesh", "plot3"},
      {"test", "surface", "gaussian", "sample", "benchmark"}
    },
    {
      "saveas",
      "2D & 3D Visualization",
      "Save figure as image (PNG/BMP) or video (MP4/AVI)",
      {"saveas(filename)", "saveas(filename, format)"},
      {
        {"filename", "Target file path string (e.g. 'figure.png', 'orbit.mp4', 'sweep.mp4')."},
        {"format", "Optional file format ('png', 'bmp', 'mp4', 'avi'). Inferred from extension if omitted."}
      },
      "Export Capabilities:\n"
      "  - Images: Lossless PNG with anti-aliasing or standard BMP.\n"
      "  - Videos: Hardware-accelerated H.264 MP4 via Windows Media Foundation, or uncompressed AVI.\n"
      "  - 3D Figures: Automatically records 120-frame 360-degree turntable video.\n"
      "  - 2D Figures: Automatically records 120-frame animation sweep video.",
      {
        "saveas('peaks.png')",
        "saveas('turntable.mp4')",
        "saveas('plot2d_sweep.mp4')"
      },
      {"exportgraphics", "plot", "surf", "plot3"},
      {"save", "export", "image", "video", "mp4", "png", "bmp", "avi", "h264", "recording"}
    },
    {
      "exportgraphics",
      "2D & 3D Visualization",
      "Export plot graphic to file",
      {"exportgraphics(filename)"},
      {
        {"filename", "Target file path string (e.g. 'figure.png', 'video.mp4')."}
      },
      "Convenience alias matching MATLAB exportgraphics for saving high-resolution graphics and videos.",
      {
        "exportgraphics('plot.png')"
      },
      {"saveas", "plot", "surf"},
      {"export", "graphic", "image", "video", "png", "mp4"}
    },
    {
      "hold",
      "2D & 3D Visualization",
      "Retain current plot when adding new data",
      {"hold on", "hold off", "hold"},
      {
        {"on", "Retains current plot curves and surfaces when subsequent plot commands run."},
        {"off", "Clears previous plot data before drawing new curves."}
      },
      "Controls whether graphics objects are replaced or added to the active figure window.",
      {
        "plot(1:10, sin(1:10)); hold on; plot(1:10, cos(1:10)); hold off"
      },
      {"clf", "plot", "plot3"},
      {"retain", "freeze", "multiple", "curves", "overlap"}
    },
    {
      "clf",
      "2D & 3D Visualization",
      "Clear active figure window",
      {"clf"},
      {},
      "Clears all series, surfaces, vectors, and data tips from both 2-D and 3-D visualization canvases.",
      {
        "clf"
      },
      {"hold", "plot", "surf"},
      {"clear", "figure", "canvas", "reset"}
    },

    // Linear Algebra & Solvers
    {
      "inv",
      "Linear Algebra & Solvers",
      "Matrix inverse using LU / Householder QR decomposition",
      {"Y = inv(A)"},
      {
        {"A", "Square numeric matrix (N-by-N double). Must be non-singular (det(A) != 0)."}
      },
      "Calculates the matrix inverse Y such that A * Y = eye(N). Powered by Eigen 3.4 with SIMD / AVX2 on CPU, and GPU acceleration when enabled.",
      {
        "A = [4, 7; 2, 6]; B = inv(A); A * B  % returns identity eye(2)"
      },
      {"det", "rank", "mldivide"},
      {"inverse", "invert", "matrix", "lu", "qr", "solve", "linear algebra"}
    },
    {
      "det",
      "Linear Algebra & Solvers",
      "Matrix determinant",
      {"d = det(A)"},
      {
        {"A", "Square numeric matrix (N-by-N double)."}
      },
      "Calculates the scalar determinant of square matrix A via PartialPivLU.",
      {
        "det([1, 2; 3, 4])  % returns -2"
      },
      {"inv", "rank"},
      {"determinant", "matrix", "singular", "eigen"}
    },
    {
      "rank",
      "Linear Algebra & Solvers",
      "Numerical matrix rank",
      {"r = rank(A)"},
      {
        {"A", "Numeric matrix (M-by-N double)."}
      },
      "Calculates the number of linearly independent rows or columns of A.",
      {
        "rank([1, 2; 2, 4])  % returns 1"
      },
      {"inv", "det"},
      {"rank", "dimension", "independent", "linear algebra"}
    },
    {
      "mldivide",
      "Linear Algebra & Solvers",
      "Matrix left divide / linear system solver (A \\ B)",
      {"X = A \\ B"},
      {
        {"A", "Coefficient matrix (M-by-N double)."},
        {"B", "Right-hand side vector or matrix (M-by-K double)."}
      },
      "Solves the system of linear equations A * X = B. For square systems (M=N), uses LU/QR decomposition. For rectangular systems, finds the minimum norm least-squares solution.",
      {
        "A = [1, 2; 3, 4]; b = [5; 11]; x = A \\ b  % returns [1; 2]"
      },
      {"inv", "det", "rank"},
      {"backslash", "slash", "divide", "solver", "linear system", "equations", "least squares"}
    },

    // Vector Operations & Spatial Rotations
    {
      "norm",
      "Vector Operations & Rotations",
      "Euclidean vector norm / matrix norm",
      {"n = norm(V)"},
      {
        {"V", "Numeric vector or matrix."}
      },
      "Calculates the Euclidean 2-norm: sqrt(sum(V .^ 2)).",
      {
        "norm([3, 4])  % returns 5"
      },
      {"dot", "cross"},
      {"norm", "magnitude", "length", "euclidean", "vector"}
    },
    {
      "dot",
      "Vector Operations & Rotations",
      "Vector inner dot product",
      {"d = dot(U, V)"},
      {
        {"U, V", "Numeric vectors of matching dimension."}
      },
      "Calculates the scalar dot product: sum(U .* V).",
      {
        "dot([1, 2, 3], [4, 5, 6])  % returns 32"
      },
      {"cross", "norm"},
      {"dot", "scalar product", "inner product", "vector"}
    },
    {
      "cross",
      "Vector Operations & Rotations",
      "3-D vector cross product",
      {"W = cross(U, V)"},
      {
        {"U, V", "3-element vectors in 3-D space."}
      },
      "Calculates the vector cross product W = U x V, orthogonal to both U and V.",
      {
        "cross([1, 0, 0], [0, 1, 0])  % returns [0, 0, 1]"
      },
      {"dot", "norm"},
      {"cross", "orthogonal", "perpendicular", "vector", "3d"}
    },
    {
      "rot2d",
      "Vector Operations & Rotations",
      "2-D rotation matrix",
      {"R = rot2d(theta)"},
      {
        {"theta", "Rotation angle in radians (scalar double)."}
      },
      "Generates 2x2 rotation matrix: [cos(theta), -sin(theta); sin(theta), cos(theta)].",
      {
        "R = rot2d(pi/4); v = [1; 0]; v_rot = R * v"
      },
      {"rotx", "roty", "rotz"},
      {"rotation", "2d", "angle", "radians", "matrix"}
    },
    {
      "rotx",
      "Vector Operations & Rotations",
      "3-D rotation matrix about X-axis",
      {"R = rotx(theta)"},
      {
        {"theta", "Rotation angle about X-axis in radians."}
      },
      "Generates 3x3 orthogonal rotation matrix about the X-axis.",
      {
        "R = rotx(pi/2)"
      },
      {"roty", "rotz", "rot2d"},
      {"rotx", "rotation", "3d", "x-axis", "matrix"}
    },
    {
      "roty",
      "Vector Operations & Rotations",
      "3-D rotation matrix about Y-axis",
      {"R = roty(theta)"},
      {
        {"theta", "Rotation angle about Y-axis in radians."}
      },
      "Generates 3x3 orthogonal rotation matrix about the Y-axis.",
      {
        "R = roty(pi/2)"
      },
      {"rotx", "rotz", "rot2d"},
      {"roty", "rotation", "3d", "y-axis", "matrix"}
    },
    {
      "rotz",
      "Vector Operations & Rotations",
      "3-D rotation matrix about Z-axis",
      {"R = rotz(theta)"},
      {
        {"theta", "Rotation angle about Z-axis in radians."}
      },
      "Generates 3x3 orthogonal rotation matrix about the Z-axis.",
      {
        "R = rotz(pi/4)"
      },
      {"rotx", "roty", "rot2d"},
      {"rotz", "rotation", "3d", "z-axis", "matrix"}
    },

    // Array Creation & Generators
    {
      "zeros",
      "Array Creation & Generators",
      "Array of all zeros",
      {"zeros(N)", "zeros(M, N)"},
      {
        {"N", "Size for square N-by-N array."},
        {"M, N", "Row and column dimensions."}
      },
      "Allocates a contiguous double-precision matrix initialized with zeros.",
      {
        "zeros(3)",
        "zeros(2, 4)"
      },
      {"ones", "eye", "rand"},
      {"zeros", "allocate", "matrix", "initialization"}
    },
    {
      "ones",
      "Array Creation & Generators",
      "Array of all ones",
      {"ones(N)", "ones(M, N)"},
      {
        {"N", "Size for square N-by-N array."},
        {"M, N", "Row and column dimensions."}
      },
      "Allocates a contiguous matrix filled with 1.0.",
      {
        "ones(2, 3)"
      },
      {"zeros", "eye", "rand"},
      {"ones", "matrix", "allocate"}
    },
    {
      "eye",
      "Array Creation & Generators",
      "Identity matrix",
      {"eye(N)", "eye(M, N)"},
      {
        {"N", "Dimension of square identity matrix with 1s on main diagonal."}
      },
      "Creates an identity matrix with 1s on the main diagonal and 0s elsewhere.",
      {
        "eye(3)"
      },
      {"zeros", "ones", "inv"},
      {"identity", "eye", "diagonal", "unit matrix"}
    },
    {
      "rand",
      "Array Creation & Generators",
      "Uniformly distributed pseudorandom numbers",
      {"rand", "rand(N)", "rand(M, N)"},
      {
        {"M, N", "Dimensions of array to generate."}
      },
      "Generates double-precision numbers uniformly distributed in the interval [0, 1).",
      {
        "rand(3, 3)"
      },
      {"randn", "zeros", "ones"},
      {"random", "uniform", "stochastic", "numbers"}
    },
    {
      "randn",
      "Array Creation & Generators",
      "Normally distributed pseudorandom numbers",
      {"randn", "randn(N)", "randn(M, N)"},
      {
        {"M, N", "Dimensions of array to generate."}
      },
      "Generates random numbers from standard normal distribution (mean = 0, variance = 1).",
      {
        "randn(4, 4)"
      },
      {"rand", "zeros"},
      {"normal", "gaussian", "bell curve", "random"}
    },
    {
      "linspace",
      "Array Creation & Generators",
      "Linearly spaced vector",
      {"linspace(X1, X2)", "linspace(X1, X2, N)"},
      {
        {"X1, X2", "Endpoints of the interval."},
        {"N", "Number of points (scalar integer, default 100)."}
      },
      "Generates a 1-by-N row vector of evenly spaced points between X1 and X2 inclusive.",
      {
        "linspace(0, 1, 5)  % [0.0, 0.25, 0.5, 0.75, 1.0]"
      },
      {"colon", "plot"},
      {"linspace", "linear", "spacing", "vector", "range"}
    },
    {
      "colon",
      "Array Creation & Generators",
      "Regularly spaced vector (colon operator :)",
      {"start:stop", "start:step:stop"},
      {
        {"start", "Initial value of sequence."},
        {"step", "Increment step size (defaults to 1 if omitted)."},
        {"stop", "Upper bound limit."}
      },
      "Creates an evenly spaced vector: [start, start+step, start+2*step, ...].",
      {
        "1:5        % [1, 2, 3, 4, 5]",
        "0:0.2:1    % [0.0, 0.2, 0.4, 0.6, 0.8, 1.0]"
      },
      {"linspace", "zeros"},
      {"colon", "range", "sequence", "step", "vector"}
    },

    // Elementary Mathematics & Trigonometry
    {
      "sin",
      "Elementary Mathematics & Trigonometry",
      "Sine of argument in radians",
      {"Y = sin(X)"},
      {
        {"X", "Input angle in radians (scalar, vector, or matrix)."}
      },
      "Calculates the trigonometric sine of each element of X.",
      {
        "sin(pi/2)  % returns 1"
      },
      {"cos", "tan", "asin"},
      {"sin", "sine", "trigonometry", "radians"}
    },
    {
      "cos",
      "Elementary Mathematics & Trigonometry",
      "Cosine of argument in radians",
      {"Y = cos(X)"},
      {
        {"X", "Input angle in radians."}
      },
      "Calculates the trigonometric cosine of each element of X.",
      {
        "cos(0)  % returns 1"
      },
      {"sin", "tan", "acos"},
      {"cos", "cosine", "trigonometry", "radians"}
    },
    {
      "tan",
      "Elementary Mathematics & Trigonometry",
      "Tangent of argument in radians",
      {"Y = tan(X)"},
      {
        {"X", "Input angle in radians."}
      },
      "Calculates the trigonometric tangent of each element of X.",
      {
        "tan(pi/4)  % returns 1"
      },
      {"sin", "cos", "atan"},
      {"tan", "tangent", "trigonometry"}
    },
    {
      "exp",
      "Elementary Mathematics & Trigonometry",
      "Exponential e^X",
      {"Y = exp(X)"},
      {
        {"X", "Input argument."}
      },
      "Computes the natural exponential e^x for each element of X.",
      {
        "exp(1)  % returns 2.7183"
      },
      {"log", "log10", "power"},
      {"exp", "exponential", "euler", "math"}
    },
    {
      "log",
      "Elementary Mathematics & Trigonometry",
      "Natural logarithm (base e)",
      {"Y = log(X)"},
      {
        {"X", "Input values (must be > 0)."}
      },
      "Computes the natural logarithm ln(X) of each element.",
      {
        "log(exp(2))  % returns 2"
      },
      {"exp", "log10"},
      {"log", "logarithm", "natural", "ln"}
    },
    {
      "sqrt",
      "Elementary Mathematics & Trigonometry",
      "Square root",
      {"Y = sqrt(X)"},
      {
        {"X", "Non-negative input values."}
      },
      "Computes the square root of each element.",
      {
        "sqrt([4, 9, 16])  % returns [2, 3, 4]"
      },
      {"power", "exp"},
      {"sqrt", "square root", "radical"}
    },

    // Array Inspection & Statistics
    {
      "size",
      "Array Dimensions & Statistics",
      "Array dimensions",
      {"d = size(A)"},
      {
        {"A", "Numeric matrix or array."}
      },
      "Returns a 1-by-2 row vector [numRows, numCols] describing the dimensions of array A.",
      {
        "size(zeros(3, 5))  % returns [3, 5]"
      },
      {"length", "numel"},
      {"size", "dimensions", "rows", "cols", "shape"}
    },
    {
      "length",
      "Array Dimensions & Statistics",
      "Length of largest array dimension",
      {"L = length(V)"},
      {
        {"V", "Vector or matrix."}
      },
      "Returns max(size(V)). For a vector, returns the number of elements.",
      {
        "length(1:10)  % returns 10"
      },
      {"size", "numel"},
      {"length", "count", "vector size"}
    },
    {
      "numel",
      "Array Dimensions & Statistics",
      "Total number of elements in array",
      {"n = numel(A)"},
      {
        {"A", "Numeric array or matrix."}
      },
      "Returns the scalar count of elements: rows * cols.",
      {
        "numel(zeros(4, 5))  % returns 20"
      },
      {"size", "length"},
      {"numel", "count", "elements"}
    },

    // GPU Computing & Hardware
    {
      "gpuDevice",
      "GPU Computing & Hardware",
      "Query active discrete GPU (dGPU), VRAM, and driver acceleration",
      {"gpuDevice", "dev = gpuDevice"},
      {},
      "Hardware Detection & Acceleration:\n"
      "  - Automatically binds to discrete GPU (dGPU: NVIDIA, AMD, Intel Arc) via DXGI.\n"
      "  - Reports dedicated onboard VRAM, shared system memory, OpenGL renderer, and compute backend.\n"
      "  - Automatically initializes NVIDIA CUDA driver API when available.\n"
      "  - Seamlessly falls back to Host CPU (Eigen 3.4 / C++20 SIMD AVX2/FMA) when no dGPU is present.",
      {
        "gpuDevice"
      },
      {"gpuArray", "gather"},
      {"gpu", "dgpu", "cuda", "vram", "hardware", "nvidia", "amd", "intel", "acceleration", "fallback", "cpu"}
    },
    {
      "gpuArray",
      "GPU Computing & Hardware",
      "Transfer host array to GPU device memory",
      {"G = gpuArray(X)"},
      {
        {"X", "Host CPU matrix or array."}
      },
      "Transfers data to high-speed GPU onboard VRAM for hardware-accelerated linear algebra.",
      {
        "A = gpuArray(rand(2000));"
      },
      {"gather", "gpuDevice"},
      {"gpu", "cuda", "vram", "transfer", "device"}
    },
    {
      "gather",
      "GPU Computing & Hardware",
      "Transfer GPU array back to host CPU memory",
      {"X = gather(G)"},
      {
        {"G", "GPU-allocated matrix."}
      },
      "Transfers GPU device memory back to host CPU RAM.",
      {
        "X = gather(G);"
      },
      {"gpuArray", "gpuDevice"},
      {"gather", "host", "cpu", "transfer", "retrieve"}
    },

    // Session & Workspace Management
    {
      "format",
      "Session & Workspace Management",
      "Set Command Window numerical precision display",
      {"format short", "format long"},
      {
        {"short", "Scaled 4-decimal digit display (e.g. 3.1416)."},
        {"long", "Full 15-16 decimal digit IEEE 754 double precision (e.g. 3.141592653589793)."}
      },
      "Sets the numerical formatting mode across all command evaluations and terminal printing.",
      {
        "format long; pi",
        "format short; pi"
      },
      {"who", "whos", "clc"},
      {"format", "precision", "digits", "display", "short", "long"}
    },
    {
      "who",
      "Session & Workspace Management",
      "List variable names in current workspace",
      {"who", "whos"},
      {},
      "Displays names of all variables currently defined in the active workspace. 'whos' adds dimensions, bytes, class, and execution device (CPU / dGPU).",
      {
        "who",
        "whos"
      },
      {"clear", "clc"},
      {"who", "whos", "variables", "workspace"}
    },
    {
      "clear",
      "Session & Workspace Management",
      "Remove variables from workspace memory",
      {"clear", "clear all", "clear var1 var2 ..."},
      {},
      "Frees memory by removing specified variables (or all variables if called without arguments).",
      {
        "clear",
        "clear A B"
      },
      {"who", "whos", "clc"},
      {"clear", "reset", "workspace", "delete", "variables"}
    },
    {
      "clc",
      "Session & Workspace Management",
      "Clear Command Window output screen",
      {"clc"},
      {},
      "Clears all scrolled terminal text in the Command Window, resetting cursor to top.",
      {
        "clc"
      },
      {"clear", "help"},
      {"clc", "clear screen", "terminal"}
    },
    {
      "tic",
      "Session & Workspace Management",
      "Start stopwatch timer for execution profiling",
      {"tic", "toc", "elapsed = toc"},
      {},
      "Measures elapsed execution time between tic and toc with high-resolution microsecond precision.",
      {
        "tic; A = rand(1000) * rand(1000); toc"
      },
      {"format"},
      {"tic", "toc", "timer", "benchmark", "profile", "stopwatch"}
    }
  };
  return db;
}

static void parseHelpTopic(const std::string& rawTopic, std::string& primary, std::string& query) {
  primary.clear();
  query.clear();

  std::string s = trim(rawTopic);
  if (s.empty()) return;

  // Strip enclosing '<' ... '>' or '(' ... ')'
  if (s.front() == '<' && s.back() == '>') {
    s = s.substr(1, s.size() - 2);
    s = trim(s);
  } else if (s.front() == '(' && s.back() == ')') {
    s = s.substr(1, s.size() - 2);
    s = trim(s);
  }

  // Strip outer quotes
  if ((s.front() == '\'' && s.back() == '\'') || (s.front() == '"' && s.back() == '"')) {
    s = s.substr(1, s.size() - 2);
    s = trim(s);
  }

  // Check for comma separator: <func, query>
  size_t commaPos = s.find(',');
  if (commaPos != std::string::npos) {
    primary = trim(s.substr(0, commaPos));
    query = trim(s.substr(commaPos + 1));
  } else {
    primary = s;
    query = "";
  }

  // Clean internal delimiters
  auto cleanStr = [](std::string& str) {
    while (!str.empty() && (str.front() == '<' || str.front() == '(' || str.front() == '\'' || str.front() == '"')) {
      str.erase(str.begin());
    }
    while (!str.empty() && (str.back() == '>' || str.back() == ')' || str.back() == '\'' || str.back() == '"')) {
      str.pop_back();
    }
    str = trim(str);
  };
  cleanStr(primary);
  cleanStr(query);
}

static std::string toLowerStr(const std::string& s) {
  std::string res = s;
  std::transform(res.begin(), res.end(), res.begin(), [](unsigned char c) { return (char)::tolower(c); });
  return res;
}

static std::string formatFullHelpEntry(const HelpEntry& item, const std::string& query = "") {
  std::ostringstream ss;
  std::string upperName = item.name;
  std::transform(upperName.begin(), upperName.end(), upperName.begin(), ::toupper);

  ss << upperName << " - " << item.brief << "\n";
  ss << "Category: " << item.category << "\n\n";

  ss << "Usage & Syntax:\n";
  for (const auto& sig : item.signatures) {
    ss << "  " << sig << "\n";
  }
  ss << "\n";

  if (!item.params.empty()) {
    ss << "Parameters & Arguments:\n";
    for (const auto& p : item.params) {
      ss << "  " << std::left << std::setw(14) << p.name << " " << p.desc << "\n";
    }
    ss << "\n";
  }

  if (!item.details.empty()) {
    ss << "Details & Features:\n";
    std::istringstream stream(item.details);
    std::string line;
    while (std::getline(stream, line)) {
      ss << "  " << line << "\n";
    }
    ss << "\n";
  }

  if (!item.examples.empty()) {
    ss << "Examples:\n";
    for (const auto& ex : item.examples) {
      ss << "  " << ex << "\n";
    }
    ss << "\n";
  }

  if (!item.seeAlso.empty()) {
    ss << "See also: ";
    for (size_t i = 0; i < item.seeAlso.size(); ++i) {
      if (i > 0) ss << ", ";
      ss << item.seeAlso[i];
    }
    ss << "\n";
  }

  // If query is provided, highlight query matches
  if (!query.empty()) {
    std::string lowerQuery = toLowerStr(query);
    ss << "\n[Query Match for '" << query << "':]\n";
    bool foundInItem = false;
    if (toLowerStr(item.details).find(lowerQuery) != std::string::npos ||
        toLowerStr(item.brief).find(lowerQuery) != std::string::npos) {
      ss << "  Matched topic '" << query << "' within " << item.name << " documentation.\n";
      foundInItem = true;
    }
    for (const auto& p : item.params) {
      if (toLowerStr(p.desc).find(lowerQuery) != std::string::npos) {
        ss << "  Parameter '" << p.name << "': " << p.desc << "\n";
        foundInItem = true;
      }
    }
    if (!foundInItem) {
      ss << "  Associated keyword match for '" << query << "'.\n";
    }

    // Check other functions matching query
    const auto& db = getHelpDatabase();
    std::vector<std::string> relatedMatches;
    for (const auto& other : db) {
      if (other.name != item.name) {
        if (toLowerStr(other.name).find(lowerQuery) != std::string::npos ||
            toLowerStr(other.brief).find(lowerQuery) != std::string::npos ||
            toLowerStr(other.details).find(lowerQuery) != std::string::npos) {
          relatedMatches.push_back(other.name + " (" + other.brief + ")");
        } else {
          for (const auto& kw : other.keywords) {
            if (toLowerStr(kw).find(lowerQuery) != std::string::npos) {
              relatedMatches.push_back(other.name + " (" + other.brief + ")");
              break;
            }
          }
        }
      }
    }
    if (!relatedMatches.empty()) {
      ss << "\nRelated Functions matching '" << query << "':\n";
      for (const auto& r : relatedMatches) {
        ss << "  - " << r << "\n";
      }
    }
  }

  return ss.str();
}

std::string getHelpText(const std::string& rawTopic) {
  std::string primary, query;
  parseHelpTopic(rawTopic, primary, query);

  const auto& db = getHelpDatabase();

  // If topic is empty, list all available functions categorized cleanly
  if (primary.empty() || primary == "all" || primary == "functions" || primary == "dir") {
    std::ostringstream ss;
    ss << "OpenMat Help System - Available Functions & Commands:\n\n";

    std::vector<std::string> categories;
    for (const auto& item : db) {
      if (std::find(categories.begin(), categories.end(), item.category) == categories.end()) {
        categories.push_back(item.category);
      }
    }

    for (const auto& cat : categories) {
      ss << "  " << cat << ":\n";
      for (const auto& item : db) {
        if (item.category == cat) {
          std::string sig = item.signatures.empty() ? item.name : item.signatures.front();
          ss << "    " << std::left << std::setw(23) << sig << " - " << item.brief << "\n";
        }
      }
      ss << "\n";
    }

    ss << "Help Query Commands:\n"
       << "  help <function>       - Detailed documentation, parameters, and examples (e.g. 'help <plot>')\n"
       << "  help <func, query>    - Target function documentation and related query topics (e.g. 'help <plot, video>')\n"
       << "  help <query>          - Search across all functions and descriptions (e.g. 'help random', 'help matrix inverse')\n";
    return ss.str();
  }

  std::string lowerPrimary = toLowerStr(primary);

  // 1. Check exact function match
  for (const auto& item : db) {
    if (toLowerStr(item.name) == lowerPrimary) {
      return formatFullHelpEntry(item, query);
    }
  }

  // 2. Not an exact function match: Perform search across entire database
  std::string searchPhrase = lowerPrimary;
  if (!query.empty()) searchPhrase += " " + toLowerStr(query);

  std::vector<const HelpEntry*> matches;
  for (const auto& item : db) {
    bool match = false;
    if (toLowerStr(item.name).find(lowerPrimary) != std::string::npos ||
        toLowerStr(item.brief).find(lowerPrimary) != std::string::npos ||
        toLowerStr(item.details).find(lowerPrimary) != std::string::npos ||
        toLowerStr(item.category).find(lowerPrimary) != std::string::npos) {
      match = true;
    } else {
      for (const auto& kw : item.keywords) {
        if (toLowerStr(kw).find(lowerPrimary) != std::string::npos) {
          match = true;
          break;
        }
      }
      for (const auto& sig : item.signatures) {
        if (toLowerStr(sig).find(lowerPrimary) != std::string::npos) {
          match = true;
          break;
        }
      }
    }

    if (!match && !query.empty()) {
      std::string lq = toLowerStr(query);
      if (toLowerStr(item.name).find(lq) != std::string::npos ||
          toLowerStr(item.brief).find(lq) != std::string::npos ||
          toLowerStr(item.details).find(lq) != std::string::npos) {
        match = true;
      }
    }

    if (match) {
      matches.push_back(&item);
    }
  }

  if (matches.size() == 1) {
    return formatFullHelpEntry(*matches.front(), query);
  }

  if (!matches.empty()) {
    std::ostringstream ss;
    ss << "Search Results for '" << rawTopic << "' (" << matches.size() << " functions found):\n\n";
    for (const auto* item : matches) {
      std::string sig = item->signatures.empty() ? item->name : item->signatures.front();
      ss << "  " << std::left << std::setw(23) << sig << " [" << item->category << "]\n";
      ss << "    " << item->brief << "\n\n";
    }
    ss << "Type 'help <function>' for complete parameter usage and examples.\n";
    return ss.str();
  }

  return "No functions or topics found matching '" + rawTopic + "'.\n"
         "Type 'help' to view the full directory of available functions.\n";
}

} // namespace

Session::Session() {
  setVariable("pi", Value(3.14159265358979323846));
  setVariable("eps", Value(2.2204460492503131e-16));
  setVariable("Inf", Value(std::numeric_limits<double>::infinity()));
  setVariable("NaN", Value(std::numeric_limits<double>::quiet_NaN()));
}

void Session::setVariable(const std::string& name, const Value& val) {
  workspace_[name] = val;
}

bool Session::hasVariable(const std::string& name) const {
  return workspace_.find(name) != workspace_.end();
}

Value Session::getVariable(const std::string& name) const {
  auto it = workspace_.find(name);
  if (it != workspace_.end()) {
    return it->second;
  }
  throw std::runtime_error("Unrecognized function or variable '" + name + "'.");
}

void Session::clear() {
  workspace_.clear();
  setVariable("pi", Value(3.14159265358979323846));
  setVariable("eps", Value(2.2204460492503131e-16));
}

void Session::clearVariable(const std::string& name) {
  workspace_.erase(name);
}

std::vector<WorkspaceVar> Session::getWorkspaceVariables() const {
  std::vector<WorkspaceVar> vars;
  for (const auto& [name, val] : workspace_) {
    WorkspaceVar v;
    v.name = name;
    v.sizeStr = val.dims().toString();
    v.classStr = std::string(className(val.classId()));
    v.deviceStr = (val.device() == backend::DeviceType::CUDA || (backend::isDgpuAvailable() && backend::isAutoGpuEnabled() && val.numel() >= 65536) ? "dGPU" : "CPU");

    if (val.isScalar()) {
      std::ostringstream ss;
      if (formatPrecision_ == FormatPrecision::Long) {
        ss << std::setprecision(15) << val.toDouble();
      } else {
        ss << std::fixed << std::setprecision(4) << val.toDouble();
      }
      v.valueStr = ss.str();
    } else {
      v.valueStr = "[" + val.dims().toString() + " " + v.classStr + "]";
    }
    vars.push_back(v);
  }
  return vars;
}

EvalResult Session::eval(const std::string& line) {
  std::string s = trim(line);
  if (s.empty()) return {true, "", true};
  if (s[0] == '%') return {true, "", true};

  // If command begins with 'help' or 'run', evaluate directly to preserve parameters/paths
  std::string lowerS = s;
  std::transform(lowerS.begin(), lowerS.end(), lowerS.begin(), [](unsigned char c) { return (char)::tolower(c); });
  if (lowerS == "help" || lowerS.rfind("help ", 0) == 0 || lowerS.rfind("help<", 0) == 0 || lowerS.rfind("help(", 0) == 0 ||
      lowerS == "run" || lowerS.rfind("run ", 0) == 0 || lowerS.rfind("run(", 0) == 0) {
    try {
      return evalStatement(s);
    } catch (const std::exception& ex) {
      return {false, std::string("Error: ") + ex.what() + "\n", false};
    }
  }

  // Split multiple statements separated by ';' or ',' at top level
  std::vector<std::pair<std::string, bool>> statements;
  std::string current;
  int depth = 0;
  bool inQuote = false;
  char quoteChar = 0;

  for (size_t i = 0; i < s.size(); ++i) {
    char c = s[i];
    if (!inQuote && (c == '\'' || c == '"')) {
      inQuote = true;
      quoteChar = c;
      current += c;
    } else if (inQuote && c == quoteChar) {
      inQuote = false;
      current += c;
    } else if (!inQuote && (c == '(' || c == '[' || c == '{' || c == '<')) {
      depth++;
      current += c;
    } else if (!inQuote && (c == ')' || c == ']' || c == '}' || c == '>')) {
      depth--;
      current += c;
    } else if (!inQuote && depth == 0 && (c == ';' || c == ',')) {
      std::string t = trim(current);
      if (!t.empty()) {
        statements.push_back({t, c == ';'});
      }
      current.clear();
    } else {
      current += c;
    }
  }
  std::string lastStr = trim(current);
  if (!lastStr.empty()) {
    statements.push_back({lastStr, false});
  }

  EvalResult combined{true, "", true};
  for (auto& [stmt, suppressedBySep] : statements) {
    if (stmt.empty()) continue;
    if (suppressedBySep && stmt.back() != ';') {
      stmt += ';';
    }
    try {
      EvalResult res = evalStatement(stmt);
      if (!res.ok) {
        return res;
      }
      combined.output += res.output;
      if (!res.suppressed) {
        combined.suppressed = false;
      }
    } catch (const std::exception& ex) {
      return {false, std::string("Error: ") + ex.what() + "\n", false};
    }
  }

  return combined;
}

EvalResult Session::evalFile(const std::string& filepath) {
  std::vector<std::string> prefixes = {
    "", "stdlib/",
    "../", "../stdlib/",
    "../../", "../../stdlib/",
    "../../../", "../../../stdlib/",
    "../../../../", "../../../../stdlib/"
  };
  std::error_code ec;
  std::string found = "";
  for (const auto& p : prefixes) {
    std::string cand = p + filepath;
    if (std::filesystem::exists(cand, ec) && !std::filesystem::is_directory(cand, ec)) {
      found = cand;
      break;
    }
    if (!cand.ends_with(".m")) {
      std::string candM = cand + ".m";
      if (std::filesystem::exists(candM, ec) && !std::filesystem::is_directory(candM, ec)) {
        found = candM;
        break;
      }
    }
  }

  if (found.empty()) {
    return {false, "Error: Unable to open script file: " + filepath + "\n", false};
  }

  std::ifstream file(found);
  if (!file.is_open()) {
    return {false, "Error: Unable to open script file: " + filepath + "\n", false};
  }

  std::ostringstream fullOutput;
  std::string line;
  while (std::getline(file, line)) {
    size_t s = line.find_first_not_of(" \t\r\n");
    if (s == std::string::npos || line[s] == '%') continue;
    auto res = eval(line);
    if (!res.ok) {
      return res;
    }
    if (!res.suppressed && !res.output.empty()) {
      fullOutput << res.output;
    }
  }
  return {true, fullOutput.str(), false};
}

EvalResult Session::evalStatement(std::string stmt) {
  stmt = trim(stmt);
  if (stmt.empty()) return {true, "", true};

  bool suppressed = false;
  if (!stmt.empty() && stmt.back() == ';') {
    suppressed = true;
    stmt.pop_back();
    stmt = trim(stmt);
  }

  // Script Execution: run <script>, run('script.m'), run("script.m")
  if (stmt == "run" || stmt.rfind("run ", 0) == 0 || stmt.rfind("run(", 0) == 0) {
    std::string target = "";
    if (stmt.rfind("run(", 0) == 0 && stmt.back() == ')') {
      target = stmt.substr(4, stmt.size() - 5);
      target = trim(target);
      if (target.size() >= 2 && ((target.front() == '\'' && target.back() == '\'') ||
                                 (target.front() == '"' && target.back() == '"'))) {
        target = target.substr(1, target.size() - 2);
      }
    } else if (stmt.rfind("run ", 0) == 0) {
      target = trim(stmt.substr(4));
      if (target.size() >= 2 && ((target.front() == '\'' && target.back() == '\'') ||
                                 (target.front() == '"' && target.back() == '"'))) {
        target = target.substr(1, target.size() - 2);
      }
    }
    if (!target.empty()) {
      return evalFile(target);
    }
  }

  // Direct script execution by script name (e.g. 'vector_rotation' or 'vector_rotation.m')
  if ((isIdentifier(stmt) && !hasVariable(stmt)) || stmt.ends_with(".m")) {
    std::vector<std::string> prefixes = {
      "", "stdlib/",
      "../", "../stdlib/",
      "../../", "../../stdlib/",
      "../../../", "../../../stdlib/",
      "../../../../", "../../../../stdlib/"
    };
    std::error_code ec;
    for (const auto& p : prefixes) {
      std::string c = p + stmt;
      if ((std::filesystem::exists(c, ec) && !std::filesystem::is_directory(c, ec)) ||
          (!c.ends_with(".m") && std::filesystem::exists(c + ".m", ec) && !std::filesystem::is_directory(c + ".m", ec))) {
        return evalFile(stmt);
      }
    }
  }

  // System & Command Line Commands
  if (stmt == "clc") {
    return {true, "", suppressed};
  }
  if (stmt == "clear" || stmt == "clear all") {
    clear();
    return {true, "", suppressed};
  }
  if (stmt == "version") {
    std::string out = "OpenMat Version: " + std::string(version()) + " (C++20/Eigen/GLFW/ImGui/CUDA)\n";
    return {true, out, false};
  }
  if (stmt == "gpuDevice") {
    auto dev = backend::getDeviceInfo();
    std::ostringstream ss;
    if (dev.isDiscrete) {
      ss << "  CUDADevice with properties:\n\n"
         << "                      Name: '" << dev.deviceName << "'\n"
         << "                     Index: 1\n"
         << "               ComputeMode: 'Default'\n"
         << "               DeviceClass: 'Discrete GPU (dGPU)'\n"
         << "                    Vendor: '" << dev.vendor << "'\n"
         << "             DriverVersion: '" << dev.driverType << "'\n"
         << "               TotalMemory: " << (dev.totalMemoryBytes / (1024 * 1024)) << " MB (" << dev.totalMemoryBytes << " bytes)\n"
         << "              SharedMemory: " << (dev.sharedMemoryBytes / (1024 * 1024)) << " MB\n"
         << "       ComputeAcceleration: 'Active (" << dev.driverType << ")'\n";
      if (dev.renderAccelerated && !dev.renderRenderer.empty()) {
        ss << "        RenderAcceleration: 'Active (" << dev.renderRenderer << ")'\n";
      }
    } else {
      ss << "  No discrete GPU detected. Falling back to Host CPU:\n\n"
         << "                      Name: '" << dev.deviceName << "'\n"
         << "               DeviceClass: 'CPU'\n"
         << "       ComputeAcceleration: 'Active (Eigen 3.4 SIMD AVX2/FMA)'\n";
      if (dev.renderAccelerated && !dev.renderRenderer.empty()) {
        ss << "        RenderAcceleration: 'Active (" << dev.renderRenderer << ")'\n";
      }
    }
    return {true, ss.str(), false};
  }
  if (stmt == "format short") {
    formatPrecision_ = FormatPrecision::Short;
    return {true, "", suppressed};
  }
  if (stmt == "format long") {
    formatPrecision_ = FormatPrecision::Long;
    return {true, "", suppressed};
  }
  if (stmt == "hold on") {
    holdState_ = true;
    return {true, "", suppressed};
  }
  if (stmt == "hold off") {
    holdState_ = false;
    return {true, "", suppressed};
  }
  if (stmt == "hold") {
    holdState_ = !holdState_;
    return {true, holdState_ ? "Hold is on\n" : "Hold is off\n", suppressed};
  }
  if (stmt == "help" || stmt.rfind("help ", 0) == 0 || stmt.rfind("help<", 0) == 0 || stmt.rfind("help(", 0) == 0) {
    std::string topic = "";
    if (stmt.size() > 4) {
      topic = stmt.substr(4);
      while (!topic.empty() && topic.front() == ' ') topic.erase(topic.begin());
    }
    return {true, getHelpText(topic), false};
  }
  if (stmt == "peaks") {
    Value p = evalExpression("peaks(35)");
    setVariable("ans", p);
    if (!holdState_ && plotClearCb_) {
      plotClearCb_(true);
    }
    if (plot3dCb_) {
      std::vector<double> z(35 * 35);
      for (size_t i = 0; i < 35 * 35; ++i) z[i] = p.asArray().getScalar(i);
      plot3dCb_("surf(peaks)", 35, 35, z);
    }
    return {true, p.formatMatlab("ans", formatPrecision_), false};
  }
  if (stmt.rfind("disp(", 0) == 0 && stmt.back() == ')') {
    std::string inner = stmt.substr(5, stmt.size() - 6);
    Value v = evalExpression(inner);
    std::string out = "";
    if (v.classId() == ClassID::Char) {
      const char* chars = reinterpret_cast<const char*>(v.asArray().rawData());
      out = std::string(chars, v.numel()) + "\n";
    } else {
      out = v.formatMatlab("", formatPrecision_);
    }
    return {true, out, false};
  }
  if (stmt == "whos" || stmt == "who") {
    std::ostringstream ss;
    ss << "  Variables in Workspace:\n\n";
    ss << "  Name       Size        Bytes  Class\n";
    ss << "  ====       ====        =====  =====\n";
    for (const auto& v : getWorkspaceVariables()) {
      ss << "  " << std::left << std::setw(10) << v.name
         << std::setw(12) << v.sizeStr
         << std::setw(7) << (hasVariable(v.name) ? getVariable(v.name).numel() * 8 : 0)
         << v.classStr;
      if (v.deviceStr == "GPU") ss << " (GPU)";
      ss << "\n";
    }
    ss << "\n";
    return {true, ss.str(), false};
  }

  // Assignment: name = expr
  size_t eqPos = stmt.find('=');
  if (eqPos != std::string::npos && (eqPos + 1 >= stmt.size() || stmt[eqPos + 1] != '=') &&
      (eqPos == 0 || stmt[eqPos - 1] != '=' && stmt[eqPos - 1] != '~' && stmt[eqPos - 1] != '<' && stmt[eqPos - 1] != '>')) {
    std::string lhs = trim(stmt.substr(0, eqPos));
    std::string rhs = trim(stmt.substr(eqPos + 1));
    if (isIdentifier(lhs)) {
      Value val = evalExpression(rhs);
      setVariable(lhs, val);
      std::string out = "";
      if (!suppressed) {
        out = val.formatMatlab(lhs, formatPrecision_);
      }
      return {true, out, suppressed};
    }
  }

  // Expression without explicit assignment -> assign to 'ans'
  Value val = evalExpression(stmt);
  setVariable("ans", val);
  std::string out = "";
  if (!suppressed) {
    out = val.formatMatlab("ans", formatPrecision_);
  }
  return {true, out, suppressed};
}

Value Session::evalExpression(std::string expr) {
  expr = trim(expr);
  if (expr.empty()) return Value(Array());

  // String literal: '...' or "..."
  if (expr.size() >= 2 && ((expr.front() == '\'' && expr.back() == '\'') ||
                           (expr.front() == '"' && expr.back() == '"'))) {
    return Value(Array(expr.substr(1, expr.size() - 2)));
  }

  // 1. Matrix literal: [1, 2; 3, 4]
  if (expr.front() == '[' && expr.back() == ']') {
    std::string content = expr.substr(1, expr.size() - 2);
    std::vector<std::string> rows;
    size_t start = 0;
    int depth = 0;
    for (size_t i = 0; i < content.size(); ++i) {
      if (content[i] == '[' || content[i] == '(') depth++;
      else if (content[i] == ']' || content[i] == ')') depth--;
      else if (content[i] == ';' && depth == 0) {
        rows.push_back(content.substr(start, i - start));
        start = i + 1;
      }
    }
    rows.push_back(content.substr(start));

    std::vector<std::vector<double>> matrixValues;
    for (const auto& rStr : rows) {
      std::vector<double> rowVals;
      std::string cleanRow = trim(rStr);
      for (char& c : cleanRow) if (c == ',') c = ' ';
      std::istringstream ss(cleanRow);
      std::string token;
      while (ss >> token) {
        Value tv = evalExpression(token);
        if (tv.isScalar()) {
          rowVals.push_back(tv.toDouble());
        } else {
          for (size_t k = 0; k < tv.numel(); ++k) {
            rowVals.push_back(tv.asArray().getScalar(k));
          }
        }
      }
      if (!rowVals.empty()) matrixValues.push_back(rowVals);
    }

    if (matrixValues.empty()) return Value(Array::zeros(Dims(0, 0)));
    size_t numRows = matrixValues.size();
    size_t numCols = matrixValues[0].size();
    for (size_t r = 1; r < numRows; ++r) {
      if (matrixValues[r].size() != numCols) {
        throw std::runtime_error("Dimensions of arrays being concatenated are not consistent.");
      }
    }

    Array arr(Dims(numRows, numCols), ClassID::Double);
    for (size_t r = 0; r < numRows; ++r) {
      for (size_t c = 0; c < numCols; ++c) {
        arr.set(r, c, matrixValues[r][c]);
      }
    }
    return Value(arr);
  }

  // 2. Transpose operator suffix: expr'
  if (expr.size() > 1 && expr.back() == '\'') {
    Value inner = evalExpression(expr.substr(0, expr.size() - 1));
    return Value(inner.asArray().transpose());
  }

  // 3. Colon range: start:step:stop or start:stop
  size_t colonCount = 0;
  int depth = 0;
  for (char c : expr) {
    if (c == '(' || c == '[') depth++;
    else if (c == ')' || c == ']') depth--;
    else if (c == ':' && depth == 0) colonCount++;
  }
  if (colonCount == 1 || colonCount == 2) {
    std::vector<std::string> parts;
    size_t prev = 0;
    depth = 0;
    for (size_t i = 0; i < expr.size(); ++i) {
      if (expr[i] == '(' || expr[i] == '[') depth++;
      else if (expr[i] == ')' || expr[i] == ']') depth--;
      else if (expr[i] == ':' && depth == 0) {
        parts.push_back(expr.substr(prev, i - prev));
        prev = i + 1;
      }
    }
    parts.push_back(expr.substr(prev));

    if (parts.size() == 2) {
      double start = evalExpression(parts[0]).toDouble();
      double stop = evalExpression(parts[1]).toDouble();
      return Value(Array::colon(start, 1.0, stop));
    } else if (parts.size() == 3) {
      double start = evalExpression(parts[0]).toDouble();
      double step = evalExpression(parts[1]).toDouble();
      double stop = evalExpression(parts[2]).toDouble();
      return Value(Array::colon(start, step, stop));
    }
  }

  // 4. Binary operations (+, -, *, /, \, .*, ./, .^)
  auto findOp = [&](const std::vector<std::string>& ops) -> std::pair<size_t, std::string> {
    int pDepth = 0;
    for (int i = static_cast<int>(expr.size()) - 1; i >= 0; --i) {
      if (expr[i] == ')' || expr[i] == ']') pDepth++;
      else if (expr[i] == '(' || expr[i] == '[') pDepth--;
      else if (pDepth == 0) {
        for (const auto& op : ops) {
          if (i + op.size() <= expr.size() && expr.substr(i, op.size()) == op) {
            if ((op == "-" || op == "+") && (i == 0 || expr[i - 1] == '(' || expr[i - 1] == '[' ||
                expr[i - 1] == '+' || expr[i - 1] == '-' || expr[i - 1] == '*' || expr[i - 1] == '/')) {
              continue;
            }
            return {static_cast<size_t>(i), op};
          }
        }
      }
    }
    return {std::string::npos, ""};
  };

  // Addition and Subtraction
  auto [addPos, addOp] = findOp({"+", "-"});
  if (addPos != std::string::npos) {
    Value left = evalExpression(expr.substr(0, addPos));
    Value right = evalExpression(expr.substr(addPos + 1));
    return (addOp == "+") ? Value::plus(left, right) : Value::minus(left, right);
  }

  // Multiplications and Divisions (*, /, \, .*, ./)
  auto [mulPos, mulOp] = findOp({".*", "./", "*", "/", "\\"});
  if (mulPos != std::string::npos) {
    Value left = evalExpression(expr.substr(0, mulPos));
    Value right = evalExpression(expr.substr(mulPos + mulOp.size()));
    if (mulOp == "*") return Value::mtimes(left, right);
    if (mulOp == ".*") return Value::times(left, right);
    if (mulOp == "./" || mulOp == "/") return Value::rdivide(left, right);
    if (mulOp == "\\") return Value::solve(left, right);
  }

  // Powers (.^ or ^)
  auto [powPos, powOp] = findOp({".^", "^"});
  if (powPos != std::string::npos) {
    Value left = evalExpression(expr.substr(0, powPos));
    Value right = evalExpression(expr.substr(powPos + powOp.size()));
    return Value::power(left, right);
  }

  // 5. Function calls: func(arg1, arg2, ...)
  size_t openParen = expr.find('(');
  if (openParen != std::string::npos && expr.back() == ')') {
    std::string fn = trim(expr.substr(0, openParen));
    std::string argsStr = expr.substr(openParen + 1, expr.size() - openParen - 2);

    std::vector<std::string> argTokens;
    size_t aStart = 0;
    int aDepth = 0;
    for (size_t i = 0; i < argsStr.size(); ++i) {
      if (argsStr[i] == '(' || argsStr[i] == '[') aDepth++;
      else if (argsStr[i] == ')' || argsStr[i] == ']') aDepth--;
      else if (argsStr[i] == ',' && aDepth == 0) {
        argTokens.push_back(argsStr.substr(aStart, i - aStart));
        aStart = i + 1;
      }
    }
    if (aStart < argsStr.size() || !argsStr.empty()) {
      argTokens.push_back(argsStr.substr(aStart));
    }

    std::vector<Value> args;
    for (const auto& at : argTokens) {
      std::string t = trim(at);
      if (!t.empty()) args.push_back(evalExpression(t));
    }

    // Array Constructors
    if (fn == "zeros") {
      if (args.empty()) return Value(Array::zeros(Dims(0, 0)));
      if (args.size() == 1) {
        size_t n = static_cast<size_t>(args[0].toDouble());
        return Value(Array::zeros(Dims(n, n)));
      }
      return Value(Array::zeros(Dims(static_cast<size_t>(args[0].toDouble()),
                                     static_cast<size_t>(args[1].toDouble()))));
    }
    if (fn == "ones") {
      if (args.empty()) return Value(Array::ones(Dims(1, 1)));
      if (args.size() == 1) {
        size_t n = static_cast<size_t>(args[0].toDouble());
        return Value(Array::ones(Dims(n, n)));
      }
      return Value(Array::ones(Dims(static_cast<size_t>(args[0].toDouble()),
                                    static_cast<size_t>(args[1].toDouble()))));
    }
    if (fn == "eye") {
      size_t n = args.empty() ? 1 : static_cast<size_t>(args[0].toDouble());
      size_t m = args.size() > 1 ? static_cast<size_t>(args[1].toDouble()) : n;
      return Value(Array::eye(n, m));
    }
    if (fn == "rand") {
      if (args.empty()) return Value(Array::rand(Dims(1, 1)));
      if (args.size() == 1) {
        size_t n = static_cast<size_t>(args[0].toDouble());
        return Value(Array::rand(Dims(n, n)));
      }
      return Value(Array::rand(Dims(static_cast<size_t>(args[0].toDouble()),
                                    static_cast<size_t>(args[1].toDouble()))));
    }
    if (fn == "randn") {
      if (args.empty()) return Value(Array::randn(Dims(1, 1)));
      if (args.size() == 1) {
        size_t n = static_cast<size_t>(args[0].toDouble());
        return Value(Array::randn(Dims(n, n)));
      }
      return Value(Array::randn(Dims(static_cast<size_t>(args[0].toDouble()),
                                     static_cast<size_t>(args[1].toDouble()))));
    }
    if (fn == "linspace") {
      double d1 = args.size() > 0 ? args[0].toDouble() : 0.0;
      double d2 = args.size() > 1 ? args[1].toDouble() : 1.0;
      size_t n = args.size() > 2 ? static_cast<size_t>(args[2].toDouble()) : 100;
      return Value(Array::linspace(d1, d2, n));
    }
    if (fn == "peaks") {
      size_t n = args.empty() ? 35 : static_cast<size_t>(args[0].toDouble());
      if (n < 2) n = 35;
      Array arr(Dims(n, n), ClassID::Double);
      double step = 6.0 / (n - 1);
      for (size_t r = 0; r < n; ++r) {
        double y = -3.0 + r * step;
        for (size_t c = 0; c < n; ++c) {
          double x = -3.0 + c * step;
          double z = 3.0 * (1.0 - x) * (1.0 - x) * std::exp(-x * x - (y + 1.0) * (y + 1.0))
                   - 10.0 * (x / 5.0 - x * x * x - y * y * y * y * y) * std::exp(-x * x - y * y)
                   - (1.0 / 3.0) * std::exp(-(x + 1.0) * (x + 1.0) - y * y);
          arr.set(r, c, z);
        }
      }
      return Value(arr);
    }

    // 2D Plotting: takes 1 x and 1 y, or 1 x and multiple y functions
    if (fn == "plot" && !args.empty()) {
      if (plot2dCb_) {
        if (!holdState_ && plotClearCb_) {
          plotClearCb_(false);
        }
        if (args.size() == 1) {
          std::vector<double> x(args[0].numel()), y(args[0].numel());
          for (size_t i = 0; i < args[0].numel(); ++i) {
            x[i] = static_cast<double>(i + 1);
            y[i] = args[0].asArray().getScalar(i);
          }
          plot2dCb_("y", x, y);
        } else {
          const auto& xVal = args[0];
          std::vector<double> x(xVal.numel());
          for (size_t i = 0; i < xVal.numel(); ++i) {
            x[i] = xVal.asArray().getScalar(i);
          }

          for (size_t k = 1; k < args.size(); ++k) {
            const auto& yVal = args[k];
            size_t count = std::min(x.size(), yVal.numel());
            std::vector<double> subX(count), subY(count);
            for (size_t i = 0; i < count; ++i) {
              subX[i] = x[i];
              subY[i] = yVal.asArray().getScalar(i);
            }
            std::string label = (args.size() == 2 ? "y" : "y" + std::to_string(k));
            plot2dCb_(label, subX, subY);
          }
        }
      }
      return Value(0.0);
    }

    // 3D Plotting: plot3(x, y, z) or plot3(x, y, z1, z2)
    if (fn == "plot3" && args.size() >= 3) {
      if (plot3dCurveCb_) {
        if (!holdState_ && plotClearCb_) {
          plotClearCb_(true);
        }
        const auto& xVal = args[0];
        const auto& yVal = args[1];
        size_t count = std::min(xVal.numel(), yVal.numel());
        std::vector<double> x(count), y(count);
        for (size_t i = 0; i < count; ++i) {
          x[i] = xVal.asArray().getScalar(i);
          y[i] = yVal.asArray().getScalar(i);
        }

        for (size_t k = 2; k < args.size(); ++k) {
          const auto& zVal = args[k];
          size_t c = std::min(count, zVal.numel());
          std::vector<double> subX(c), subY(c), subZ(c);
          for (size_t i = 0; i < c; ++i) {
            subX[i] = x[i];
            subY[i] = y[i];
            subZ[i] = zVal.asArray().getScalar(i);
          }
          std::string label = (args.size() == 3 ? "Trajectory" : "Trajectory " + std::to_string(k - 1));
          plot3dCurveCb_(label, subX, subY, subZ);
        }
      }
      return Value(0.0);
    }

    // 3D Surfaces: surf(Z), mesh(Z)
    if ((fn == "surf" || fn == "mesh") && !args.empty()) {
      if (plot3dCb_) {
        if (!holdState_ && plotClearCb_) {
          plotClearCb_(true);
        }
        const auto& zVal = args[0];
        size_t rows = zVal.dims().rows();
        size_t cols = zVal.dims().cols();
        std::vector<double> z(rows * cols);
        for (size_t i = 0; i < rows * cols; ++i) {
          z[i] = zVal.asArray().getScalar(i);
        }
        plot3dCb_(fn == "surf" ? "Surface Plot" : "Mesh Plot", rows, cols, z);
      }
      return Value(0.0);
    }

    // Vector Operations & Norms
    if (fn == "norm" && !args.empty()) {
      double sumSq = 0.0;
      for (size_t i = 0; i < args[0].numel(); ++i) {
        double v = args[0].asArray().getScalar(i);
        sumSq += v * v;
      }
      return Value(std::sqrt(sumSq));
    }
    if (fn == "dot" && args.size() >= 2) {
      size_t count = std::min(args[0].numel(), args[1].numel());
      double dotProd = 0.0;
      for (size_t i = 0; i < count; ++i) {
        dotProd += args[0].asArray().getScalar(i) * args[1].asArray().getScalar(i);
      }
      return Value(dotProd);
    }
    if (fn == "cross" && args.size() >= 2) {
      if (args[0].numel() < 3 || args[1].numel() < 3) {
        throw std::runtime_error("CROSS requires vectors of length 3.");
      }
      double u1 = args[0].asArray().getScalar(0);
      double u2 = args[0].asArray().getScalar(1);
      double u3 = args[0].asArray().getScalar(2);
      double v1 = args[1].asArray().getScalar(0);
      double v2 = args[1].asArray().getScalar(1);
      double v3 = args[1].asArray().getScalar(2);

      Array res(Dims(1, 3), ClassID::Double);
      res.setScalar(0, u2 * v3 - u3 * v2);
      res.setScalar(1, u3 * v1 - u1 * v3);
      res.setScalar(2, u1 * v2 - u2 * v1);
      return Value(res);
    }

    // Rotation Matrices
    if (fn == "rot2d" && !args.empty()) {
      double th = args[0].toDouble();
      Array m(Dims(2, 2), ClassID::Double);
      m.set(0, 0, std::cos(th));
      m.set(0, 1, -std::sin(th));
      m.set(1, 0, std::sin(th));
      m.set(1, 1, std::cos(th));
      return Value(m);
    }
    if (fn == "rotx" && !args.empty()) {
      double th = args[0].toDouble();
      Array m = Array::eye(3);
      m.set(1, 1, std::cos(th));
      m.set(1, 2, -std::sin(th));
      m.set(2, 1, std::sin(th));
      m.set(2, 2, std::cos(th));
      return Value(m);
    }
    if (fn == "roty" && !args.empty()) {
      double th = args[0].toDouble();
      Array m = Array::eye(3);
      m.set(0, 0, std::cos(th));
      m.set(0, 2, std::sin(th));
      m.set(2, 0, -std::sin(th));
      m.set(2, 2, std::cos(th));
      return Value(m);
    }
    if (fn == "rotz" && !args.empty()) {
      double th = args[0].toDouble();
      Array m = Array::eye(3);
      m.set(0, 0, std::cos(th));
      m.set(0, 1, -std::sin(th));
      m.set(1, 0, std::sin(th));
      m.set(1, 1, std::cos(th));
      return Value(m);
    }

    // Elementary math
    if (fn == "disp" && !args.empty()) return args[0];
    if (fn == "sin" && !args.empty()) return Value::sin(args[0]);
    if (fn == "cos" && !args.empty()) return Value::cos(args[0]);
    if (fn == "tan" && !args.empty()) return Value::tan(args[0]);
    if (fn == "exp" && !args.empty()) return Value::exp(args[0]);
    if (fn == "log" && !args.empty()) return Value::log(args[0]);
    if (fn == "sqrt" && !args.empty()) return Value::sqrt(args[0]);
    if (fn == "abs" && !args.empty()) return Value::abs(args[0]);

    // Reductions
    if (fn == "sum" && !args.empty()) return Value::sum(args[0]);
    if (fn == "mean" && !args.empty()) return Value::mean(args[0]);
    if (fn == "min" && !args.empty()) return Value::min(args[0]);
    if (fn == "max" && !args.empty()) return Value::max(args[0]);

    // Linear algebra
    if (fn == "inv" && !args.empty()) return Value::inv(args[0]);
    if (fn == "det" && !args.empty()) return Value(Value::det(args[0]));
    if (fn == "rank" && !args.empty()) return Value(static_cast<double>(Value::rank(args[0])));

    // GPU transfers
    if (fn == "gpuArray" && !args.empty()) return Value(args[0].asArray().toGpu());
    if (fn == "gather" && !args.empty()) return Value(args[0].asArray().toCpu());

    // Variable Indexing: A(r, c)
    if (hasVariable(fn) && !args.empty()) {
      Value target = getVariable(fn);
      if (args.size() == 1) {
        size_t idx1 = static_cast<size_t>(args[0].toDouble());
        if (idx1 < 1 || idx1 > target.numel()) throw std::out_of_range("Index exceeds matrix dimensions.");
        return Value(target.asArray().getScalar(idx1 - 1));
      } else if (args.size() == 2) {
        size_t r1 = static_cast<size_t>(args[0].toDouble());
        size_t c1 = static_cast<size_t>(args[1].toDouble());
        if (r1 < 1 || r1 > target.dims().rows() || c1 < 1 || c1 > target.dims().cols()) {
          throw std::out_of_range("Index exceeds matrix dimensions.");
        }
        return Value(target.asArray().get(r1 - 1, c1 - 1));
      }
    }
  }

  // 6. Variable lookup
  if (isIdentifier(expr)) {
    return getVariable(expr);
  }

  // 7. Numeric literal
  try {
    size_t idx = 0;
    double d = std::stod(expr, &idx);
    if (idx == expr.size()) {
      return Value(d);
    }
  } catch (...) {}

  throw std::runtime_error("Syntax error or unrecognized expression: '" + expr + "'");
}

} // namespace openmat
