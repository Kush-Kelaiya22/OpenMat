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
  std::vector<double> X; // size rows*cols
  std::vector<double> Y;
  std::vector<double> Z;
  double minZ = 0.0;
  double maxZ = 1.0;
};

class Plot3D {
public:
  Plot3D();

  void setSurface(const SurfaceData& data);
  void generatePeaks(size_t n = 35);

  void render(const char* title, bool* p_open = nullptr);

  bool hasData() const { return surface_.rows > 0 && surface_.cols > 0; }

  // 3D Camera parameters
  float azimuth = -37.5f;   // degrees (MATLAB default)
  float elevation = 30.0f;  // degrees (MATLAB default)
  float zoom = 1.0f;
  ImVec2 pan = ImVec2(0.0f, 0.0f);
  Plot3DMode mode = Plot3DMode::Surface;
  Colormap colormap = Colormap::Parula;
  float lineWidth = 1.5f;

  void resetView();

private:
  ImU32 getColorForHeight(double normalized) const;
  ImVec2 project(float x, float y, float z, ImVec2 center, float scale) const;

  SurfaceData surface_;
  bool isDragging_ = false;
  bool isPanning_ = false;
  ImVec2 lastMousePos_;

  // Data tip inspection in 3D
  bool showDataTip_ = false;
  float tipX_ = 0.0f, tipY_ = 0.0f, tipZ_ = 0.0f;
  ImVec2 tipScreenPos_;
};

} // namespace openmat::ide
