#pragma once
#include <vector>
#include <string>
#include <chrono>
#include "imgui.h"
#include "media_export.hpp"

namespace openmat::ide {

enum class Plot3DMode {
  ShadedFaceted, // Surface with mesh grid lines
  ShadedSmooth,  // Smooth lit surface without mesh lines
  Wireframe,     // Wireframe mesh lines only
  Points         // Point cloud / scatter
};

enum class Colormap {
  Parula,
  Jet,
  Viridis,
  Hot,
  Cool,
  Plasma,
  Turbo,
  Desmos,
  DesmosSunset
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
  void clearSurface();
  void clearAll();
  void generatePeaks(size_t n = 35);

  void render(const char* title, bool* p_open = nullptr);

  bool hasData() const { return (surface_.rows > 0 && surface_.cols > 0) || !curves_.empty() || !vectors_.empty(); }

  void setDarkMode(bool dark) { isDark_ = dark; }

  // 3D Camera parameters
  float azimuth = -37.5f;   // degrees
  float elevation = 30.0f;  // degrees
  float zoom = 1.0f;
  ImVec2 pan = ImVec2(0.0f, 0.0f);
  Plot3DMode mode = Plot3DMode::ShadedFaceted;
  Colormap colormap = Colormap::Parula;
  float lineWidth = 1.5f;

  // Visual Enhancements
  bool enableLighting = true;
  bool showColorbar = true;
  bool showTriad = true;
  bool showGrid = true;
  bool showBox = false;           // Default to clean open Desmos style instead of closed box
  bool showBackdropPlanes = true; // 3 Dynamic backdrop planes (XY, XZ, YZ) always rendered at back of plot
  bool showPlaneFills = true;     // Acrylic flat shade fill for the 3 planes
  bool showPlaneNumbers = true;   // Dynamic tick numbering along plane edges
  bool desmosStyleAxes = false;   // Desmos 3D origin axes + 3D coordinate numbers + ground disc
  bool dualToneShading = true;  // Desmos 3D dual-tone (underside) shading
  bool specularGloss = true;    // Desmos 3D silky specular highlight
  bool showMeshOverlay = true;  // Desmos 3D contour lines on surface
  float surfaceAlpha = 0.95f;   // Desmos 3D surface opacity (0.2 to 1.0)
  bool holdState = false;
  float zScale = 1.0f;          // Vertical exaggeration (0.1x to 5.0x)
  float lightAzimuth = 45.0f;   // degrees
  float lightElevation = 45.0f; // degrees
  std::string plotTitle;
  std::string xLabel = "X";
  std::string yLabel = "Y";
  std::string zLabel = "Z";

  // Object Rotations
  float rotAngleX = 0.0f; // degrees
  float rotAngleY = 0.0f;
  float rotAngleZ = 0.0f;

  void resetView();
  void setViewIsometric() { azimuth = -37.5f; elevation = 30.0f; }
  void setViewTop()       { azimuth = 0.0f;   elevation = 90.0f; }
  void setViewFront()     { azimuth = 0.0f;   elevation = 0.0f;  }
  void setViewSide()      { azimuth = 90.0f;  elevation = 0.0f;  }
  void clearDataTip()     { showDataTip_ = false; isTipPinned_ = false; }

  // Zoom helpers
  void zoomIn(float factor = 1.25f);
  void zoomOut(float factor = 1.25f);

  // Media save & recording
  bool saveImage(const std::string& path = "plot3d.png");
  bool startTurntableRecording(const std::string& path = "plot3d_turntable.mp4", int totalFrames = 120, int fps = 30);
  bool startLiveRecording(const std::string& path = "plot3d_live.mp4", int fps = 30);
  void stopRecording();
  bool isRecording() const { return recorder_.isRecording(); }
  void showNotification(const std::string& msg);

  // Window Detachment / Multi-Viewport controls
  void separateToWindow() { needUndock_ = true; isUndocked_ = true; }
  void dockToMain(unsigned int mainDockId = 0) { needRedock_ = true; isUndocked_ = false; targetDockId_ = mainDockId; }
  bool isSeparatedWindow() const { return isUndocked_; }

private:
  void transformWorldPoint(float x, float y, float z, float& ox, float& oy, float& oz) const;
  ImU32 getColorForHeight(double normalized, float lightingFactor = 1.0f, bool isBackface = false, float spec = 0.0f) const;
  ImVec2 project(float x, float y, float z, ImVec2 center, float scale) const;
  void drawBackdropPlanes(ImDrawList* drawList, ImVec2 center, float scale,
                          float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
  void drawGridAndBox(ImDrawList* drawList, ImVec2 center, float scale,
                      float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
  void drawDesmosAxesAndGrid(ImDrawList* drawList, ImVec2 center, float scale,
                             float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
  void drawColorbar(ImDrawList* drawList, ImVec2 canvasPos, ImVec2 canvasSize, double minZ, double maxZ);
  void drawOrientationTriad(ImDrawList* drawList, ImVec2 canvasPos, ImVec2 canvasSize);
  void inspectNearestVertex(ImVec2 mousePos, ImVec2 center, float scale);

  struct Quad3D {
    ImVec2 p0, p1, p2, p3;
    float depth;
    ImU32 color;
    bool isBackface = false;
  };
  std::vector<Quad3D> quadsCache_;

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
  bool isTipPinned_ = false;
  float tipX_ = 0.0f, tipY_ = 0.0f, tipZ_ = 0.0f;
  ImVec2 tipScreenPos_;

  bool showTransformPanel_ = false;
  int selectedCurveIdx_ = 0;

  // Media recording & canvas bounds
  MediaRecorderState recorder_;
  float canvasScreenX_ = 0.0f;
  float canvasScreenY_ = 0.0f;
  float canvasWidth_ = 0.0f;
  float canvasHeight_ = 0.0f;
  std::string statusToast_;
  std::chrono::steady_clock::time_point toastTime_;
  float turntableStartAzimuth_ = 0.0f;

  // Window separation state
  bool needUndock_ = false;
  bool needRedock_ = false;
  bool isUndocked_ = false;
  unsigned int targetDockId_ = 0;
};

} // namespace openmat::ide
