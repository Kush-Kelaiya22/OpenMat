#include "openmat/session.hpp"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"
#include <sstream>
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

std::string getHelpText(const std::string& topic) {
  std::string t = trim(topic);
  std::transform(t.begin(), t.end(), t.begin(), ::tolower);

  if (t.empty()) {
    return
      "OpenMat Help System - Available Function Directory:\n\n"
      "  Linear Algebra:\n"
      "    inv        - Matrix inverse (Eigen Householder / LU)\n"
      "    det        - Matrix determinant\n"
      "    rank       - Matrix rank\n"
      "    \\          - Matrix left divide / linear system solver (A \\ b)\n\n"
      "  Vector Operations & Rotations:\n"
      "    norm       - Euclidean vector / matrix norm\n"
      "    dot        - Dot product of two vectors\n"
      "    cross      - Cross product of two 3-D vectors\n"
      "    rot2d      - 2-D rotation matrix: rot2d(theta)\n"
      "    rotx       - 3-D rotation matrix about X-axis: rotx(theta)\n"
      "    roty       - 3-D rotation matrix about Y-axis: roty(theta)\n"
      "    rotz       - 3-D rotation matrix about Z-axis: rotz(theta)\n\n"
      "  Matrix Constructors & Generators:\n"
      "    zeros      - Zeros array: zeros(n) or zeros(m, n)\n"
      "    ones       - Ones array: ones(n) or ones(m, n)\n"
      "    eye        - Identity matrix: eye(n)\n"
      "    rand       - Uniformly distributed random numbers\n"
      "    randn      - Normally distributed random numbers\n"
      "    linspace   - Linearly spaced vector: linspace(x1, x2, n)\n"
      "    colon      - Colon operator: start:stop or start:step:stop\n\n"
      "  Graphics & Visualization:\n"
      "    plot       - 2-D line plot: plot(x, y) or plot(x, y1, y2, ...)\n"
      "    plot3      - 3-D curve plot: plot3(x, y, z) or plot3(x, y, z1, z2)\n"
      "    surf       - 3-D shaded surface plot with orbit camera\n"
      "    mesh       - 3-D wireframe mesh plot\n"
      "    peaks      - Example 3-D surface function\n"
      "    saveas     - Save figure as image (PNG/BMP) or video (AVI): saveas('plot.png')\n"
      "    exportgraphics - Export plot graphic to file: exportgraphics('plot.png')\n\n"
      "  Numerical Precision & Format:\n"
      "    format short - Standard 4 decimal digit display\n"
      "    format long  - Full 15-16 decimal digit IEEE double precision\n\n"
      "  System & GPU:\n"
      "    gpuDevice  - Query GPU status, compute capability, and VRAM\n"
      "    gpuArray   - Transfer matrix to GPU device memory\n"
      "    gather     - Transfer matrix from GPU back to host CPU\n"
      "    whos       - Display variables in current workspace\n"
      "    clear      - Remove all variables from workspace\n"
      "    clc        - Clear Command Window screen\n\n"
      "Type 'help <function>' for detailed documentation on any topic (e.g. 'help plot').\n";
  }

  if (t == "plot") {
    return
      "PLOT  Linear 2-D plot.\n\n"
      "  plot(X, Y) plots vector Y versus vector X.\n"
      "  plot(X, Y1, Y2, ...) plots multiple functions Y1, Y2, ... against the same X.\n"
      "  plot(Y) plots the columns of Y versus their index.\n\n"
      "  Interactive 2D Visualization features:\n"
      "  - Click on any curve or intersection to drop a persistent Data Tip\n"
      "  - Line width / thickness slider in toolbar (1.0 to 8.0 px)\n"
      "  - Color picker, line style (solid/dashed), and markers per line series\n"
      "  - Automatic curve intersection calculation\n\n"
      "  Example:\n"
      "    x = linspace(0, 2*pi, 100);\n"
      "    y1 = sin(x);\n"
      "    y2 = cos(x);\n"
      "    plot(x, y1, y2)\n";
  }

  if (t == "plot3") {
    return
      "PLOT3  Plot lines and points in 3-D space.\n\n"
      "  plot3(X, Y, Z) plots a 3-D trajectory curve through coordinates X, Y, Z.\n"
      "  plot3(X, Y, Z1, Z2, ...) plots multiple curves over the same X, Y.\n\n"
      "  Interactive 3D Camera Controls:\n"
      "  - Left-Click Drag: Rotate camera azimuth and elevation\n"
      "  - Mouse Wheel / Right-Click: Zoom\n"
      "  - Middle-Click: Pan camera\n\n"
      "  Example:\n"
      "    t = linspace(0, 10*pi, 500);\n"
      "    x = sin(t); y = cos(t); z = t;\n"
      "    plot3(x, y, z)\n";
  }

  if (t == "surf" || t == "mesh" || t == "peaks") {
    return
      "SURF / MESH / PEAKS  3-D surface and wireframe visualization.\n\n"
      "  surf(Z) creates a shaded 3-D surface plot using matrix Z.\n"
      "  mesh(Z) creates a 3-D wireframe mesh plot of matrix Z.\n"
      "  peaks(N) generates an N-by-N test surface matrix.\n\n"
      "  Visualization options:\n"
      "  - Colormaps: Parula, Jet, Viridis, Hot\n"
      "  - 3D Data Cursor: Click on any surface point for (X, Y, Z) location\n"
      "  - Orbit camera with full 360 rotation and zoom\n\n"
      "  Example:\n"
      "    surf(peaks)\n";
  }

  if (t == "saveas" || t == "exportgraphics") {
    return
      "SAVEAS / EXPORTGRAPHICS  Save plot figures as image or video files (PNG, BMP, AVI).\n\n"
      "  saveas('plot.png') exports active figure to a lossless PNG image.\n"
      "  saveas('plot.bmp') exports active figure to a BMP image.\n"
      "  saveas('turntable.avi') exports 3D view to a 360-degree turntable video.\n"
      "  saveas('animation.avi') exports 2D view to an animation video.\n\n"
      "  Example:\n"
      "    surf(peaks)\n"
      "    saveas('peaks.png')\n"
      "    saveas('orbit.avi')\n";
  }

  if (t == "format") {
    return
      "FORMAT  Set output display format and numerical precision.\n\n"
      "  format short - Scaled fixed point format with 4 decimal digits (default).\n"
      "  format long  - Scaled fixed point format with 15-16 decimal digits (full precision).\n\n"
      "  Example:\n"
      "    format long\n"
      "    pi\n";
  }

  if (t == "norm" || t == "dot" || t == "cross") {
    return
      "NORM / DOT / CROSS  Vector operations.\n\n"
      "  norm(V) calculates the Euclidean norm: sqrt(sum(V.^2))\n"
      "  dot(U, V) calculates the inner dot product: sum(U .* V)\n"
      "  cross(U, V) calculates the vector cross product in 3-D space\n\n"
      "  Example:\n"
      "    u = [1, 0, 0]; v = [0, 1, 0];\n"
      "    w = cross(u, v)   % returns [0, 0, 1]\n"
      "    d = dot(u, v)     % returns 0\n";
  }

  if (t == "rot2d" || t == "rotx" || t == "roty" || t == "rotz") {
    return
      "ROT2D / ROTX / ROTY / ROTZ  Rotation matrix generation.\n\n"
      "  rot2d(theta) - 2x2 rotation matrix for angle theta in radians.\n"
      "  rotx(theta)  - 3x3 rotation matrix about X-axis.\n"
      "  roty(theta)  - 3x3 rotation matrix about Y-axis.\n"
      "  rotz(theta)  - 3x3 rotation matrix about Z-axis.\n\n"
      "  Example:\n"
      "    R = rotz(pi/4)\n"
      "    v = [1; 0; 0];\n"
      "    v_rotated = R * v\n";
  }

  if (t == "inv" || t == "det" || t == "rank" || t == "solve" || t == "\\") {
    return
      "LINEAR ALGEBRA  Decompositions and Solvers.\n\n"
      "  inv(A)      - Matrix inverse. High precision QR / LU decomposition.\n"
      "  det(A)      - Determinant of square matrix A.\n"
      "  rank(A)     - Numerical rank of matrix A.\n"
      "  A \\ B       - Linear equation solver (A * X = B). QR with full pivoting.\n\n"
      "  Example:\n"
      "    A = [4, 1; 2, 3];\n"
      "    b = [10; 10];\n"
      "    x = A \\ b\n";
  }

  if (t == "gpudevice" || t == "gpuarray" || t == "gather") {
    return
      "GPU COMPUTING  NVIDIA CUDA Hardware Acceleration.\n\n"
      "  gpuDevice   - Displays active NVIDIA GPU, compute capability, and memory.\n"
      "  gpuArray(X) - Transfers host matrix X to CUDA high-bandwidth device memory.\n"
      "  gather(G)   - Transfers GPU array G back to host memory.\n\n"
      "  OpenMat automatically leverages GPU power for large workloads.\n"
      "  Runs transparently on CPU if no NVIDIA GPU is available without crashing.\n";
  }

  return "No help available for '" + topic + "'. Type 'help' for available topics.\n";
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
    } else if (!inQuote && (c == '(' || c == '[' || c == '{')) {
      depth++;
      current += c;
    } else if (!inQuote && (c == ')' || c == ']' || c == '}')) {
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

EvalResult Session::evalStatement(std::string stmt) {
  stmt = trim(stmt);
  if (stmt.empty()) return {true, "", true};

  bool suppressed = false;
  if (!stmt.empty() && stmt.back() == ';') {
    suppressed = true;
    stmt.pop_back();
    stmt = trim(stmt);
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
  if (stmt == "help" || stmt.rfind("help ", 0) == 0) {
    std::string topic = "";
    if (stmt.size() > 5) topic = stmt.substr(5);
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
