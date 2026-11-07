#pragma once
#include <string>
#include <vector>
#include <utility>
#include "openmat/session.hpp"

namespace openmat::ide {

struct PlotSeries {
  std::string name;
  std::vector<double> x;
  std::vector<double> y;
  bool isScatter = false;
};

class App {
public:
  App();
  void init();
  void drawFrame();

private:
  void drawDockspace();
  void drawToolstrip();
  void drawCommandWindow();
  void drawWorkspace();
  void drawCurrentFolder();
  void drawEditor();
  void drawHistory();
  void drawFigures();
  void executeCommandLine(const std::string& line);
  void executeEditorCode();

  Session session_;
  std::vector<std::pair<std::string, bool>> log_; // text, isError
  std::vector<std::string> history_;
  char input_[2048] = {};
  char editor_[32768] =
      "% MATLAB-Compatible Demo Script in OpenMat\n"
      "% Linear algebra, trigonometry, and plotting\n\n"
      "x = linspace(0, 4*pi, 200);\n"
      "y1 = sin(x);\n"
      "y2 = cos(x) .* 0.8;\n\n"
      "A = [4, 1, 2; 1, 5, 1; 2, 1, 6];\n"
      "b = [1; 2; 3];\n"
      "x_sol = A \\ b;\n\n"
      "detA = det(A);\n"
      "whos;\n";

  bool firstLayout_ = true;
  bool scrollToBottom_ = false;

  // Active plot figures
  std::vector<PlotSeries> activePlots_;
  bool figureOpen_ = true;
};

} // namespace openmat::ide
