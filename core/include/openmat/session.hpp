#pragma once
#include "openmat/value.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace openmat {

struct WorkspaceVar {
  std::string name;
  std::string sizeStr;
  std::string classStr;
  std::string valueStr;
  std::string deviceStr;
};

struct StoredEquation {
  std::string name;
  std::vector<std::string> params;
  std::string expression;
  std::string rawDefinition;
};

struct HelpParamInfo {
  std::string name;
  std::string type;
  std::string defaultVal;
  std::string desc;
};

struct HelpSummary {
  std::string name;
  std::string category;
  std::string brief;
  std::string signature;
  std::string details;
  std::string example;
  std::vector<HelpParamInfo> params;
};

struct EvalResult {
  bool ok = true;
  std::string output;
  bool suppressed = false; // true if terminated with ';'
};

class Session {
public:
  Session();

  // Evaluate a MATLAB command line or script line
  EvalResult eval(const std::string& line);

  // Evaluate a MATLAB script file (.m)
  EvalResult evalFile(const std::string& filepath);

  // Variable management
  void setVariable(const std::string& name, const Value& val);
  bool hasVariable(const std::string& name) const;
  Value getVariable(const std::string& name) const;
  void clear();
  void clearVariable(const std::string& name);

  // List all workspace variables (for Workspace panel and `whos`)
  std::vector<WorkspaceVar> getWorkspaceVariables() const;

  // Stored Equations (@(x) ... / f(x) = ...) management
  void setEquation(const std::string& name, const std::vector<std::string>& params, const std::string& expr);
  bool hasEquation(const std::string& name) const;
  StoredEquation getEquation(const std::string& name) const;
  void removeEquation(const std::string& name);
  std::vector<StoredEquation> getEquations() const;

  // Persistent Workspace & Equations Save/Load (.omat / .mat)
  bool saveWorkspace(const std::string& filepath, const std::vector<std::string>& names = {}) const;
  bool loadWorkspace(const std::string& filepath, std::string* summaryOut = nullptr);

  // Plot callbacks
  using Plot2DCallback = std::function<void(const std::string& name, const std::vector<double>& x, const std::vector<double>& y)>;
  using Plot3DCallback = std::function<void(const std::string& title, size_t rows, size_t cols, const std::vector<double>& z)>;
  using Plot3DCurveCallback = std::function<void(const std::string& name, const std::vector<double>& x, const std::vector<double>& y, const std::vector<double>& z)>;
  using PlotClearCallback = std::function<void(bool is3D)>;
  using PlotMetaCallback = std::function<void(const std::string& kind, const std::string& value)>;

  void setPlot2DCallback(Plot2DCallback cb) { plot2dCb_ = cb; }
  void setPlot3DCallback(Plot3DCallback cb) { plot3dCb_ = cb; }
  void setPlot3DCurveCallback(Plot3DCurveCallback cb) { plot3dCurveCb_ = cb; }
  void setPlotClearCallback(PlotClearCallback cb) { plotClearCb_ = cb; }
  void setPlotMetaCallback(PlotMetaCallback cb) { plotMetaCb_ = cb; }

  bool isHoldOn() const { return holdState_; }
  void setHoldOn(bool hold) { holdState_ = hold; }

  // Precision formatting
  FormatPrecision getFormatPrecision() const { return formatPrecision_; }
  void setFormatPrecision(FormatPrecision p) { formatPrecision_ = p; }

  // Interactive Help & Regex Function Catalog
  static std::vector<HelpSummary> getHelpCatalog();
  static std::vector<HelpSummary> searchHelpRegex(const std::string& pattern);
  static bool getFunctionHelp(const std::string& name, HelpSummary& out);

private:
  EvalResult evalStatement(std::string stmt);
  Value evalExpression(std::string expr);

  std::map<std::string, Value> workspace_;
  std::map<std::string, StoredEquation> equations_;
  Plot2DCallback plot2dCb_;
  Plot3DCallback plot3dCb_;
  Plot3DCurveCallback plot3dCurveCb_;
  PlotClearCallback plotClearCb_;
  PlotMetaCallback plotMetaCb_;
  bool holdState_ = false;
  FormatPrecision formatPrecision_ = FormatPrecision::Short;
};

} // namespace openmat
