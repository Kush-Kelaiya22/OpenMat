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

  // Variable management
  void setVariable(const std::string& name, const Value& val);
  bool hasVariable(const std::string& name) const;
  Value getVariable(const std::string& name) const;
  void clear();
  void clearVariable(const std::string& name);

  // List all workspace variables (for Workspace panel and `whos`)
  std::vector<WorkspaceVar> getWorkspaceVariables() const;

private:
  EvalResult evalStatement(std::string stmt);
  Value evalExpression(std::string expr);

  std::map<std::string, Value> workspace_;
};

} // namespace openmat
