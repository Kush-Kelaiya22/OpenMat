#pragma once
#include <string>
#include <vector>
#include "imgui.h"
#include "implot.h"

namespace openmat::ide {

struct Series2D {
  std::string name;
  std::vector<double> x;
  std::vector<double> y;
  ImVec4 color = ImVec4(0, 0, 0, -1);
  float thickness = 2.5f; // Default thicker line for clear visibility
};

struct IntersectionPoint {
  double x = 0.0;
  double y = 0.0;
  std::string label;
};

struct DataTip {
  double x = 0.0;
  double y = 0.0;
  std::string label;
  bool isIntersection = false;
};

class Plot2D {
public:
  Plot2D();

  void clear();
  void addSeries(const std::string& name, const std::vector<double>& x, const std::vector<double>& y,
                 float thickness = 2.5f);

  void render(const char* title, bool* p_open = nullptr);

  bool hasData() const { return !seriesList_.empty(); }

  // Global line thickness adjustment
  float defaultThickness = 2.5f;
  bool showIntersections = true;
  bool showGrid = true;

  void recomputeIntersections();

private:
  void findIntersections(const Series2D& s1, const Series2D& s2);

  std::vector<Series2D> seriesList_;
  std::vector<IntersectionPoint> intersections_;
  std::vector<DataTip> activeTips_;
};

} // namespace openmat::ide
