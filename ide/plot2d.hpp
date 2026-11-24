#pragma once
#include <string>
#include <vector>
#include <chrono>
#include "imgui.h"
#include "implot.h"
#include "media_export.hpp"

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
  bool showLegend = true;
  bool equalAspect = false;
  bool showOriginAxes = true;
  std::string plotTitle;
  std::string xLabel = "X";
  std::string yLabel = "Y";

  void setDarkMode(bool dark) { isDark_ = dark; }
  void resetView() { needResetView_ = true; hasTargetLimits_ = false; }
  void zoomBy(double factor);
  void zoomX(double factor);
  void zoomY(double factor);
  void zoomXY(double factorX, double factorY);
  void zoomAt(double mouseX, double mouseY, double factorX, double factorY);
  const ImPlotRect& currentLimits() const { return currentLimits_; }
  bool hasValidLimits() const { return hasValidLimits_; }
  const ImPlotRect& targetLimits() const { return targetLimits_; }
  bool hasTargetLimits() const { return hasTargetLimits_; }
  void recomputeIntersections();

  // Media Save and Recording
  bool saveImage(const std::string& path = "plot2d.png");
  bool startVideoRecording(const std::string& path = "plot2d_live.mp4", int fps = 30);
  bool startSweepAnimation(const std::string& path = "plot2d_sweep.mp4", int totalFrames = 120, int fps = 30);
  void stopVideoRecording();
  bool isRecordingVideo() const { return recorder_.isRecording(); }
  void showNotification(const std::string& msg);

  // Window Detachment / Multi-Viewport controls
  void separateToWindow() { needUndock_ = true; isUndocked_ = true; }
  void dockToMain(unsigned int mainDockId = 0) { needRedock_ = true; isUndocked_ = false; targetDockId_ = mainDockId; }
  bool isSeparatedWindow() const { return isUndocked_; }

private:
  void findIntersections(const Series2D& s1, const Series2D& s2);

  std::vector<Series2D> seriesList_;
  std::vector<IntersectionPoint> intersections_;
  std::vector<DataTip> activeTips_;
  int selectedSeriesIdx_ = 0;

  bool isDark_ = true;
  bool needResetView_ = false;

  // Zoom & view limits control (strictly separating setup phase from query phase)
  bool hasTargetLimits_ = false;
  ImPlotRect targetLimits_{};
  bool hasValidLimits_ = false;
  ImPlotRect currentLimits_{};

  // Media export & recording
  MediaRecorderState recorder_;
  float canvasScreenX_ = 0.0f;
  float canvasScreenY_ = 0.0f;
  float canvasWidth_ = 0.0f;
  float canvasHeight_ = 0.0f;
  std::string statusToast_;
  std::chrono::steady_clock::time_point toastTime_;
  bool showSaveModal_ = false;
  char saveFilenameBuf_[256] = "plot2d.png";
  char saveVideoFilenameBuf_[256] = "plot2d_video.mp4";

  // Window separation state
  bool needUndock_ = false;
  bool needRedock_ = false;
  bool isUndocked_ = false;
  unsigned int targetDockId_ = 0;
};

} // namespace openmat::ide
