#pragma once
#include <vector>
#include <string>
#include "imgui.h"

namespace openmat::ide {

enum class Plot3DMode {
  Surface,
  Wireframe,
  Points
};

enum class Colormap {
  Parula,
  Jet,
  Viridis,
  Hot
};

struct SurfaceData {
  std::string title = "3D Visualization";
  size_t rows = 0;
  size_t cols = 0;
  std::vector<double> X;
  std::vector<double> Y;
  std::vector<double> Z;
  double minZ = 0.0;
  double maxZ = 1.0;
};

struct Curve3D {
  std::string name;
  std::vector<double> x, y, z;
  ImVec4 color = ImVec4(0.2f, 0.6f, 1.0f, 1.0f);
  float thickness = 2.5f;
};

struct ArrowVector3D {
  std::string name;
  float u, v, w; // components
  float ox = 0.0f, oy = 0.0f, oz = 0.0f; // origin
  ImVec4 color = ImVec4(0.9f, 0.2f, 0.2f, 1.0f);
};

class Plot3D {
public:
  Plot3D();

  void setSurface(const SurfaceData& data);
  void addCurve(const std::string& name, const std::vector<double>& x,
                const std::vector<double>& y, const std::vector<double>& z);
  void addVector(const std::string& name, float u, float v, float w, float ox = 0, float oy = 0, float oz = 0);
  void clearCurves();
  void clearVectors();
  void generatePeaks(size_t n = 35);

  void render(const char* title, bool* p_open = nullptr);

  bool hasData() const { return (surface_.rows > 0 && surface_.cols > 0) || !curves_.empty() || !vectors_.empty(); }

  void setDarkMode(bool dark) { isDark_ = dark; }

  // 3D Camera parameters
  float azimuth = -37.5f;   // degrees
  float elevation = 30.0f;  // degrees
  float zoom = 1.0f;
  ImVec2 pan = ImVec2(0.0f, 0.0f);
  Plot3DMode mode = Plot3DMode::Surface;
  Colormap colormap = Colormap::Parula;
  float lineWidth = 1.5f;

  // Object Rotations
  float rotAngleX = 0.0f; // degrees
  float rotAngleY = 0.0f;
  float rotAngleZ = 0.0f;

  bool showGrid = true;
  bool showBox = true;

  void resetView();

private:
  ImU32 getColorForHeight(double normalized) const;
  ImVec2 project(float x, float y, float z, ImVec2 center, float scale) const;
  void drawGridAndBox(ImDrawList* drawList, ImVec2 center, float scale,
                      float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
  void inspectNearestVertex(ImVec2 mousePos, ImVec2 center, float scale);

  SurfaceData surface_;
  std::vector<Curve3D> curves_;
  std::vector<ArrowVector3D> vectors_;

  bool isDark_ = true;
  bool isDragging_ = false;
  bool isPanning_ = false;
  ImVec2 lastMousePos_;
  ImVec2 dragStartPos_;
  float totalDragDist_ = 0.0f;

  // Data tip inspection in 3D
  bool showDataTip_ = false;
  float tipX_ = 0.0f, tipY_ = 0.0f, tipZ_ = 0.0f;
  ImVec2 tipScreenPos_;

  bool showTransformPanel_ = false;
  int selectedCurveIdx_ = 0;
};

} // namespace openmat::ide
