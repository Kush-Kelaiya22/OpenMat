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

} // namespace

Session::Session() {
  // Pre-populate standard MATLAB constants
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
    v.deviceStr = (val.device() == backend::DeviceType::CUDA ? "GPU" : "CPU");

    if (val.isScalar()) {
      std::ostringstream ss;
      ss << std::setprecision(4) << val.toDouble();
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
  std::vector<std::pair<std::string, bool>> statements; // statement, wasSuppressedBySemicolon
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

  // System commands
  if (stmt == "clc") {
    return {true, "", suppressed};
  }
  if (stmt == "clear" || stmt == "clear all") {
    clear();
    return {true, "", suppressed};
  }
  if (stmt == "version") {
    std::string out = "OpenMat Version: " + std::string(version()) + " (C++20/Eigen/GLFW/ImGui)\n";
    return {true, out, false};
  }
  if (stmt == "gpuDevice") {
    return {true, backend::getDeviceDescription() + "\n", false};
  }

  if (stmt == "peaks") {
    Value p = evalExpression("peaks(35)");
    setVariable("ans", p);
    if (plot3dCb_) {
      std::vector<double> z(35 * 35);
      for (size_t i = 0; i < 35 * 35; ++i) z[i] = p.asArray().getScalar(i);
      plot3dCb_("surf(peaks)", 35, 35, z);
    }
    return {true, p.formatMatlab("ans"), false};
  }

  // disp(...) builtin command
  if (stmt.rfind("disp(", 0) == 0 && stmt.back() == ')') {
    std::string inner = stmt.substr(5, stmt.size() - 6);
    Value v = evalExpression(inner);
    std::string out = "";
    if (v.classId() == ClassID::Char) {
      const char* chars = reinterpret_cast<const char*>(v.asArray().rawData());
      out = std::string(chars, v.numel()) + "\n";
    } else {
      out = v.formatMatlab();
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

  // Check for assignment: name = expr
  size_t eqPos = stmt.find('=');
  // Make sure not ==
  if (eqPos != std::string::npos && (eqPos + 1 >= stmt.size() || stmt[eqPos + 1] != '=') &&
      (eqPos == 0 || stmt[eqPos - 1] != '=' && stmt[eqPos - 1] != '~' && stmt[eqPos - 1] != '<' && stmt[eqPos - 1] != '>')) {
    std::string lhs = trim(stmt.substr(0, eqPos));
    std::string rhs = trim(stmt.substr(eqPos + 1));
    if (isIdentifier(lhs)) {
      Value val = evalExpression(rhs);
      setVariable(lhs, val);
      std::string out = "";
      if (!suppressed) {
        out = val.formatMatlab(lhs);
      }
      return {true, out, suppressed};
    }
  }

  // Expression without explicit assignment -> assign to 'ans'
  Value val = evalExpression(stmt);
  setVariable("ans", val);
  std::string out = "";
  if (!suppressed) {
    out = val.formatMatlab("ans");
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
    // Split rows by ';'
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
      // Replace commas with spaces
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
  // Find top-level binary operator outside parens/brackets
  auto findOp = [&](const std::vector<std::string>& ops) -> std::pair<size_t, std::string> {
    int pDepth = 0;
    for (int i = static_cast<int>(expr.size()) - 1; i >= 0; --i) {
      if (expr[i] == ')' || expr[i] == ']') pDepth++;
      else if (expr[i] == '(' || expr[i] == '[') pDepth--;
      else if (pDepth == 0) {
        for (const auto& op : ops) {
          if (i + op.size() <= expr.size() && expr.substr(i, op.size()) == op) {
            // Avoid unary minus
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

  // Precedence 1: Addition and Subtraction
  auto [addPos, addOp] = findOp({"+", "-"});
  if (addPos != std::string::npos) {
    Value left = evalExpression(expr.substr(0, addPos));
    Value right = evalExpression(expr.substr(addPos + 1));
    return (addOp == "+") ? Value::plus(left, right) : Value::minus(left, right);
  }

  // Precedence 2: Multiplications and Divisions (*, /, \, .*, ./)
  auto [mulPos, mulOp] = findOp({".*", "./", "*", "/", "\\"});
  if (mulPos != std::string::npos) {
    Value left = evalExpression(expr.substr(0, mulPos));
    Value right = evalExpression(expr.substr(mulPos + mulOp.size()));
    if (mulOp == "*") return Value::mtimes(left, right);
    if (mulOp == ".*") return Value::times(left, right);
    if (mulOp == "./" || mulOp == "/") return Value::rdivide(left, right);
    if (mulOp == "\\") return Value::solve(left, right);
  }

  // Precedence 3: Powers (.^ or ^)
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

    // Split args by comma at top level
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

    // Builtin functions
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
    if (fn == "plot" && !args.empty()) {
      if (plot2dCb_) {
        if (args.size() == 1) {
          std::vector<double> x(args[0].numel()), y(args[0].numel());
          for (size_t i = 0; i < args[0].numel(); ++i) {
            x[i] = static_cast<double>(i + 1);
            y[i] = args[0].asArray().getScalar(i);
          }
          plot2dCb_("y", x, y);
        } else if (args.size() >= 2) {
          std::vector<double> x(args[0].numel()), y(args[1].numel());
          size_t count = std::min(x.size(), y.size());
          x.resize(count);
          y.resize(count);
          for (size_t i = 0; i < count; ++i) {
            x[i] = args[0].asArray().getScalar(i);
            y[i] = args[1].asArray().getScalar(i);
          }
          plot2dCb_("y1", x, y);
          if (args.size() >= 4) {
            std::vector<double> x2(args[2].numel()), y2(args[3].numel());
            size_t c2 = std::min(x2.size(), y2.size());
            x2.resize(c2);
            y2.resize(c2);
            for (size_t i = 0; i < c2; ++i) {
              x2[i] = args[2].asArray().getScalar(i);
              y2[i] = args[3].asArray().getScalar(i);
            }
            plot2dCb_("y2", x2, y2);
          }
        }
      }
      return Value(0.0);
    }
    if ((fn == "surf" || fn == "mesh") && !args.empty()) {
      if (plot3dCb_) {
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

    // Matrix indexing: A(r, c)
    if (hasVariable(fn) && !args.empty()) {
      Value target = getVariable(fn);
      if (args.size() == 1) {
        // Linear indexing (1-based in MATLAB!)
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
