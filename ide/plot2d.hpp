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
  ImVec4 color = ImVec4(0.0f, 0.45f, 0.85f, 1.0f);
  float thickness = 2.5f; // Thicker lines by default
  int lineStyle = 0;      // 0 = Solid, 1 = Dashed
  int marker = 0;         // 0 = None, 1 = Circle, 2 = Diamond, 3 = Square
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

  // Global settings
  float defaultThickness = 2.5f;
  bool showIntersections = true;
  bool showGrid = true;
  bool showMinorGrid = true;
  bool showFormatPanel = false;
  bool holdState = false;

  void setDarkMode(bool dark) { isDark_ = dark; }
  void resetView() { needResetView_ = true; }
  void zoomBy(float factor) { zoomFactor_ *= factor; }
  void recomputeIntersections();

private:
  void findIntersections(const Series2D& s1, const Series2D& s2);

  std::vector<Series2D> seriesList_;
  std::vector<IntersectionPoint> intersections_;
  std::vector<DataTip> activeTips_;
  int selectedSeriesIdx_ = 0;

  bool isDark_ = true;
  bool needResetView_ = false;
  float zoomFactor_ = 1.0f;
};

} // namespace openmat::ide
