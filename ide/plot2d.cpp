#include "plot2d.hpp"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace openmat::ide {

namespace {

const ImVec4 MATLAB_COLORS[7] = {
    ImVec4(0.000f, 0.447f, 0.741f, 1.0f), // MATLAB Blue
    ImVec4(0.850f, 0.325f, 0.098f, 1.0f), // MATLAB Red-Orange
    ImVec4(0.929f, 0.694f, 0.125f, 1.0f), // MATLAB Golden Yellow
    ImVec4(0.494f, 0.184f, 0.556f, 1.0f), // MATLAB Purple
    ImVec4(0.466f, 0.674f, 0.188f, 1.0f), // MATLAB Green
    ImVec4(0.301f, 0.745f, 0.933f, 1.0f), // MATLAB Cyan
    ImVec4(0.635f, 0.078f, 0.184f, 1.0f)  // MATLAB Dark Red
};

} // namespace

Plot2D::Plot2D() {
  // Ensure default ImPlot input map enables LMB click-and-hold drag pan and mouse wheel zoom
  if (ImPlot::GetCurrentContext() != nullptr) {
    ImPlotInputMap& map = ImPlot::GetInputMap();
    map.Pan = ImGuiMouseButton_Left;
    map.Fit = ImGuiMouseButton_Left;
    map.Select = ImGuiMouseButton_Right;
    map.ZoomMod = ImGuiMod_None;
    map.ZoomRate = 0.15f;
  }
}

void Plot2D::clear() {
  seriesList_.clear();
  seriesList_.shrink_to_fit();
  intersections_.clear();
  intersections_.shrink_to_fit();
  activeTips_.clear();
  activeTips_.shrink_to_fit();
  selectedSeriesIdx_ = 0;
  hasValidLimits_ = false;
  hasTargetLimits_ = false;
  needResetView_ = false;
}

void Plot2D::addSeries(const std::string& name, const std::vector<double>& x, const std::vector<double>& y,
                       float thickness) {
  Series2D s;
  if (name.empty() || name == "y") {
    s.name = "Series " + std::to_string(seriesList_.size() + 1);
  } else {
    s.name = name;
  }
  s.x = x;
  s.y = y;
  s.thickness = thickness > 0.0f ? thickness : defaultThickness;

  size_t colorIdx = seriesList_.size() % 7;
  s.color = MATLAB_COLORS[colorIdx];

  seriesList_.push_back(s);
  recomputeIntersections();
  needResetView_ = true;
  hasTargetLimits_ = false;
}

void Plot2D::recomputeIntersections() {
  intersections_.clear();
  if (seriesList_.size() < 2) return;

  for (size_t i = 0; i < seriesList_.size(); ++i) {
    for (size_t j = i + 1; j < seriesList_.size(); ++j) {
      findIntersections(seriesList_[i], seriesList_[j]);
    }
  }
}

void Plot2D::findIntersections(const Series2D& s1, const Series2D& s2) {
  size_t n1 = std::min(s1.x.size(), s1.y.size());
  size_t n2 = std::min(s2.x.size(), s2.y.size());
  if (n1 < 2 || n2 < 2) return;

  for (size_t i = 0; i + 1 < n1; ++i) {
    double x1 = s1.x[i], y1 = s1.y[i];
    double x2 = s1.x[i + 1], y2 = s1.y[i + 1];

    for (size_t j = 0; j + 1 < n2; ++j) {
      double x3 = s2.x[j], y3 = s2.y[j];
      double x4 = s2.x[j + 1], y4 = s2.y[j + 1];

      double denom = (y4 - y3) * (x2 - x1) - (x4 - x3) * (y2 - y1);
      if (std::abs(denom) < 1e-12) continue;

      double ua = ((x4 - x3) * (y1 - y3) - (y4 - y3) * (x1 - x3)) / denom;
      double ub = ((x2 - x1) * (y1 - y3) - (y2 - y1) * (x1 - x3)) / denom;

      if (ua >= 0.0 && ua <= 1.0 && ub >= 0.0 && ub <= 1.0) {
        double ix = x1 + ua * (x2 - x1);
        double iy = y1 + ua * (y2 - y1);

        bool dup = false;
        for (const auto& existing : intersections_) {
          if (std::abs(existing.x - ix) < 1e-4 && std::abs(existing.y - iy) < 1e-4) {
            dup = true;
            break;
          }
        }
        if (!dup) {
          intersections_.push_back({ix, iy, s1.name + " & " + s2.name});
        }
      }
    }
  }
}

void Plot2D::zoomBy(double factor) {
  zoomXY(factor, factor);
}

void Plot2D::zoomX(double factor) {
  zoomXY(factor, 1.0);
}

void Plot2D::zoomY(double factor) {
  zoomXY(1.0, factor);
}

void Plot2D::zoomAt(double mouseX, double mouseY, double factorX, double factorY) {
  if (factorX <= 0.0 || factorY <= 0.0) return;

  ImPlotRect baseLimits;
  if (hasTargetLimits_) {
    baseLimits = targetLimits_;
  } else if (hasValidLimits_) {
    baseLimits = currentLimits_;
  } else if (!seriesList_.empty()) {
    double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
    for (const auto& s : seriesList_) {
      for (double v : s.x) { minX = std::min(minX, v); maxX = std::max(maxX, v); }
      for (double v : s.y) { minY = std::min(minY, v); maxY = std::max(maxY, v); }
    }
    double padX = (maxX > minX) ? (maxX - minX) * 0.05 : 1.0;
    double padY = (maxY > minY) ? (maxY - minY) * 0.08 : 1.0;
    baseLimits.X.Min = minX - padX;
    baseLimits.X.Max = maxX + padX;
    baseLimits.Y.Min = minY - padY;
    baseLimits.Y.Max = maxY + padY;
  } else {
    baseLimits.X.Min = -10.0;
    baseLimits.X.Max = 10.0;
    baseLimits.Y.Min = -10.0;
    baseLimits.Y.Max = 10.0;
  }

  double spanX = baseLimits.X.Max - baseLimits.X.Min;
  double spanY = baseLimits.Y.Max - baseLimits.Y.Min;
  if (spanX <= 1e-12 || spanY <= 1e-12) return;

  double tx = (mouseX - baseLimits.X.Min) / spanX;
  double ty = (mouseY - baseLimits.Y.Min) / spanY;

  double newSpanX = spanX / factorX;
  double newSpanY = spanY / factorY;

  if (newSpanX > 1e-12 && newSpanY > 1e-12 && newSpanX < 1e12 && newSpanY < 1e12) {
    targetLimits_.X.Min = mouseX - tx * newSpanX;
    targetLimits_.X.Max = targetLimits_.X.Min + newSpanX;
    targetLimits_.Y.Min = mouseY - ty * newSpanY;
    targetLimits_.Y.Max = targetLimits_.Y.Min + newSpanY;
    hasTargetLimits_ = true;
  }
}

void Plot2D::zoomXY(double factorX, double factorY) {
  if (factorX <= 0.0 || factorY <= 0.0) return;

  ImPlotRect baseLimits;
  if (hasTargetLimits_) {
    baseLimits = targetLimits_;
  } else if (hasValidLimits_) {
    baseLimits = currentLimits_;
  } else if (!seriesList_.empty()) {
    double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
    for (const auto& s : seriesList_) {
      for (double v : s.x) { minX = std::min(minX, v); maxX = std::max(maxX, v); }
      for (double v : s.y) { minY = std::min(minY, v); maxY = std::max(maxY, v); }
    }
    double padX = (maxX > minX) ? (maxX - minX) * 0.05 : 1.0;
    double padY = (maxY > minY) ? (maxY - minY) * 0.08 : 1.0;
    baseLimits.X.Min = minX - padX;
    baseLimits.X.Max = maxX + padX;
    baseLimits.Y.Min = minY - padY;
    baseLimits.Y.Max = maxY + padY;
  } else {
    baseLimits.X.Min = -10.0;
    baseLimits.X.Max = 10.0;
    baseLimits.Y.Min = -10.0;
    baseLimits.Y.Max = 10.0;
  }

  double cx = (baseLimits.X.Min + baseLimits.X.Max) * 0.5;
  double cy = (baseLimits.Y.Min + baseLimits.Y.Max) * 0.5;
  zoomAt(cx, cy, factorX, factorY);
}

bool Plot2D::saveImage(const std::string& path) {
  if (canvasWidth_ <= 0.0f || canvasHeight_ <= 0.0f) {
    showNotification("Error: Canvas not yet rendered.");
    return false;
  }
  ImGuiIO& io = ImGui::GetIO();
  float scaleX = io.DisplayFramebufferScale.x;
  float scaleY = io.DisplayFramebufferScale.y;
  int winH = static_cast<int>(io.DisplaySize.y);
  bool ok = saveFramebufferToImage(path, canvasScreenX_, canvasScreenY_, canvasWidth_, canvasHeight_, winH, scaleX, scaleY);
  if (ok) {
    showNotification("Saved image: " + path);
  } else {
    showNotification("Failed to save image: " + path);
  }
  return ok;
}

bool Plot2D::startVideoRecording(const std::string& path, int fps) {
  if (canvasWidth_ <= 0.0f || canvasHeight_ <= 0.0f) {
    showNotification("Error: Canvas not yet rendered.");
    return false;
  }
  ImGuiIO& io = ImGui::GetIO();
  int w = static_cast<int>(canvasWidth_ * io.DisplayFramebufferScale.x);
  int h = static_cast<int>(canvasHeight_ * io.DisplayFramebufferScale.y);
  bool ok = recorder_.startLiveRecording(path, w, h, fps);
  if (ok) {
    showNotification("Recording video: " + path);
  } else {
    showNotification("Failed to start recording: " + path);
  }
  return ok;
}

bool Plot2D::startSweepAnimation(const std::string& path, int totalFrames, int fps) {
  if (canvasWidth_ <= 0.0f || canvasHeight_ <= 0.0f) {
    showNotification("Error: Canvas not yet rendered.");
    return false;
  }
  ImGuiIO& io = ImGui::GetIO();
  int w = static_cast<int>(canvasWidth_ * io.DisplayFramebufferScale.x);
  int h = static_cast<int>(canvasHeight_ * io.DisplayFramebufferScale.y);
  bool ok = recorder_.startSweep(path, w, h, totalFrames, fps);
  if (ok) {
    showNotification("Generating 2D animation video...");
  } else {
    showNotification("Failed to start sweep video: " + path);
  }
  return ok;
}

void Plot2D::stopVideoRecording() {
  if (recorder_.isRecording()) {
    recorder_.stop();
    showNotification(recorder_.statusMessage());
  }
}

void Plot2D::showNotification(const std::string& msg) {
  statusToast_ = msg;
  toastTime_ = std::chrono::steady_clock::now();
}

void Plot2D::render(const char* title, bool* p_open) {
  if (needUndock_) {
    ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_Appearing);
    needUndock_ = false;
  } else if (needRedock_) {
    if (targetDockId_ != 0) {
      ImGui::SetNextWindowDockID(targetDockId_, ImGuiCond_Always);
    }
    needRedock_ = false;
  }

  // Prevent Dear ImGui parent window from capturing mouse wheel scrolling when hovering the plot canvas
  ImGuiWindowFlags winFlags = ImGuiWindowFlags_None;
  if (canvasWidth_ > 0.0f && canvasHeight_ > 0.0f) {
    ImVec2 mPos = ImGui::GetMousePos();
    if (mPos.x >= canvasScreenX_ && mPos.x <= canvasScreenX_ + canvasWidth_ &&
        mPos.y >= canvasScreenY_ && mPos.y <= canvasScreenY_ + canvasHeight_) {
      winFlags |= ImGuiWindowFlags_NoScrollWithMouse;
    }
  }

  ImGui::Begin(title, p_open, winFlags);

  if (!hasData()) {
    ImGui::TextDisabled("No 2D plot data. Use 'plot(x, y)' or 'plot(x, y1, y2)' in Command Window.");
    ImGui::End();
    return;
  }

  auto responsiveSameLine = [](float nextItemWidth) {
    if (ImGui::GetContentRegionAvail().x >= nextItemWidth + ImGui::GetStyle().ItemSpacing.x + 4.0f) {
      ImGui::SameLine();
    }
  };

  // Navigation & View Toolbar with responsive layout
  // Row 1: View Presets, Zoom Controls & Toggles
  if (ImGui::Button("Reset View")) {
    resetView();
  }
  responsiveSameLine(90.0f);
  if (ImGui::Button("Zoom In (+)")) {
    zoomBy(1.25);
  }
  responsiveSameLine(95.0f);
  if (ImGui::Button("Zoom Out (-)")) {
    zoomBy(0.80);
  }
  responsiveSameLine(75.0f);
  if (ImGui::Button("Zoom X")) {
    zoomX(1.25);
  }
  responsiveSameLine(75.0f);
  if (ImGui::Button("Zoom Y")) {
    zoomY(1.25);
  }
  responsiveSameLine(60.0f);
  ImGui::Checkbox("Grid", &showGrid);
  responsiveSameLine(65.0f);
  ImGui::Checkbox("Minor", &showMinorGrid);
  responsiveSameLine(110.0f);
  ImGui::Checkbox("Intersections", &showIntersections);
  responsiveSameLine(85.0f);
  if (ImGui::Button(holdState ? "Hold: ON" : "Hold: OFF")) {
    holdState = !holdState;
  }
  responsiveSameLine(80.0f);
  if (ImGui::Button("Clear Tips")) {
    activeTips_.clear();
  }

  // Row 2: Media Export (Images & Videos) & Formatting
  if (ImGui::Button("Save Image")) {
    saveImage("plot2d.png");
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Save 2D Graph as PNG image (plot2d.png)");
  }
  responsiveSameLine(100.0f);
  if (!recorder_.isRecording()) {
    if (ImGui::Button("Record Video")) {
      startVideoRecording("plot2d_live.mp4", 30);
    }
    if (ImGui::IsItemHovered()) {
      ImGui::SetTooltip("Record interactive 2D pan/zoom to MP4 video (plot2d_live.mp4)");
    }
    responsiveSameLine(95.0f);
    if (ImGui::Button("Sweep Video")) {
      startSweepAnimation("plot2d_sweep.mp4", 120, 30);
    }
    if (ImGui::IsItemHovered()) {
      ImGui::SetTooltip("Automatically generate 120-frame animation sweep video (plot2d_sweep.mp4)");
    }
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 60, 60, 255));
    ImGui::Text("REC %.1fs (%d f)", recorder_.durationSeconds(), recorder_.currentFrame());
    ImGui::PopStyleColor();
    responsiveSameLine(95.0f);
    if (ImGui::Button("Stop & Save")) {
      stopVideoRecording();
    }
  }
  responsiveSameLine(100.0f);
  if (ImGui::Button(showFormatPanel ? "Hide Format" : "Format Lines")) {
    showFormatPanel = !showFormatPanel;
  }
  responsiveSameLine(120.0f);
  if (ImGui::Button(isUndocked_ ? "Dock in Main" : "Separate Window")) {
    if (isUndocked_) {
      dockToMain();
    } else {
      separateToWindow();
    }
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Pop this 2D plot out into an independent desktop window (or drag tab)");
  }
  if (ImGui::GetContentRegionAvail().x > 260.0f) {
    ImGui::SameLine();
    ImGui::TextDisabled("| Wheel: Zoom (Shift: X, Ctrl: Y) | LMB: Pan | RMB: Box Zoom | DblClick: Fit");
  }

  // Optional Line Formatting & Customization Panel
  if (showFormatPanel && !seriesList_.empty()) {
    ImGui::Separator();
    ImGui::Text("Line Formatting:");
    responsiveSameLine(120.0f);

    std::vector<const char*> names;
    for (const auto& s : seriesList_) names.push_back(s.name.c_str());

    ImGui::SetNextItemWidth(110.0f);
    ImGui::Combo("Series", &selectedSeriesIdx_, names.data(), static_cast<int>(names.size()));

    if (selectedSeriesIdx_ >= 0 && selectedSeriesIdx_ < static_cast<int>(seriesList_.size())) {
      auto& curSeries = seriesList_[selectedSeriesIdx_];
      responsiveSameLine(110.0f);
      ImGui::SetNextItemWidth(100.0f);
      ImGui::ColorEdit3("Color", (float*)&curSeries.color, ImGuiColorEditFlags_NoInputs);
      responsiveSameLine(90.0f);
      ImGui::SetNextItemWidth(80.0f);
      ImGui::SliderFloat("Thickness", &curSeries.thickness, 1.0f, 8.0f, "%.1f");
      responsiveSameLine(100.0f);
      ImGui::SetNextItemWidth(90.0f);
      const char* markers[] = {"No Marker", "Circle", "Diamond", "Square"};
      ImGui::Combo("Marker", &curSeries.marker, markers, 4);
    }
  }

  ImGui::Separator();

  // Interactive ImPlot Canvas with guaranteed minimum dimensions
  if (!showMinorGrid) {
    ImPlot::PushStyleVar(ImPlotStyleVar_MinorAlpha, 0.0f);
  }

  ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x < 100.0f) avail.x = 100.0f;
  if (avail.y < 80.0f) avail.y = 80.0f;

  if (ImPlot::BeginPlot("##Plot2DCanvas", avail)) {
    // -------------------------------------------------------------------------
    // 1. SETUP PHASE: Only Setup* functions may be called here!
    // Never call GetPlotPos, GetPlotLimits, IsPlotHovered, etc. before Setup is done!
    // -------------------------------------------------------------------------
    ImPlotAxisFlags xFlags = showGrid ? ImPlotAxisFlags_None : ImPlotAxisFlags_NoGridLines;
    ImPlotAxisFlags yFlags = showGrid ? ImPlotAxisFlags_None : ImPlotAxisFlags_NoGridLines;

    ImPlot::SetupAxis(ImAxis_X1, "X", xFlags);
    ImPlot::SetupAxis(ImAxis_Y1, "Y", yFlags);

    if (hasTargetLimits_) {
      ImPlot::SetupAxesLimits(targetLimits_.X.Min, targetLimits_.X.Max,
                              targetLimits_.Y.Min, targetLimits_.Y.Max, ImPlotCond_Always);
      hasTargetLimits_ = false;
      needResetView_ = false;
    } else if (needResetView_ && !seriesList_.empty()) {
      double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
      for (const auto& s : seriesList_) {
        for (double v : s.x) { minX = std::min(minX, v); maxX = std::max(maxX, v); }
        for (double v : s.y) { minY = std::min(minY, v); maxY = std::max(maxY, v); }
      }
      double padX = (maxX > minX) ? (maxX - minX) * 0.05 : 1.0;
      double padY = (maxY > minY) ? (maxY - minY) * 0.08 : 1.0;
      ImPlot::SetupAxesLimits(minX - padX, maxX + padX, minY - padY, maxY + padY, ImPlotCond_Always);
      needResetView_ = false;
    }

    // Explicitly finish ImPlot Setup before invoking any query or drawing operations
    ImPlot::SetupFinish();

    // -------------------------------------------------------------------------
    // 2. QUERY / INTERACTION / DRAW PHASE: Setup is finalized; queries allowed
    // -------------------------------------------------------------------------
    ImVec2 pPos = ImPlot::GetPlotPos();
    ImVec2 pSize = ImPlot::GetPlotSize();
    canvasScreenX_ = pPos.x;
    canvasScreenY_ = pPos.y;
    canvasWidth_ = pSize.x;
    canvasHeight_ = pSize.y;

    currentLimits_ = ImPlot::GetPlotLimits();
    hasValidLimits_ = true;

    if (ImPlot::IsPlotHovered()) {
      ImGuiIO& io = ImGui::GetIO();
      if (io.MouseWheel != 0.0f) {
        ImPlotPoint mousePt = ImPlot::GetPlotMousePos();
        double zoomRate = 1.15;
        double factor = (io.MouseWheel > 0.0f) ? std::pow(zoomRate, (double)io.MouseWheel)
                                               : std::pow(1.0 / zoomRate, -(double)io.MouseWheel);

        if (io.KeyShift) {
          zoomAt(mousePt.x, mousePt.y, factor, 1.0);     // Shift + Wheel: Zoom X only
        } else if (io.KeyCtrl) {
          zoomAt(mousePt.x, mousePt.y, 1.0, factor);     // Ctrl + Wheel: Zoom Y only
        } else {
          zoomAt(mousePt.x, mousePt.y, factor, factor);  // Mouse Wheel: Cursor-anchored 2D zoom
        }
      }

      if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        resetView();
      }

      if (ImGui::IsKeyPressed(ImGuiKey_Equal) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd)) zoomBy(1.25);
      if (ImGui::IsKeyPressed(ImGuiKey_Minus) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract)) zoomBy(0.80);
    }

    if (recorder_.mode() == MediaRecorderState::Mode::SweepRecording) {
      double shiftX = (currentLimits_.X.Max - currentLimits_.X.Min) * 0.005;
      targetLimits_.X.Min = currentLimits_.X.Min + shiftX;
      targetLimits_.X.Max = currentLimits_.X.Max + shiftX;
      targetLimits_.Y.Min = currentLimits_.Y.Min;
      targetLimits_.Y.Max = currentLimits_.Y.Max;
      hasTargetLimits_ = true;
    }

    // Plot each series with its individual color and line thickness
    for (const auto& s : seriesList_) {
      ImPlotSpec spec;
      spec.LineWeight = s.thickness;
      spec.LineColor = s.color;

      if (s.marker == 1) spec.Marker = ImPlotMarker_Circle;
      else if (s.marker == 2) spec.Marker = ImPlotMarker_Diamond;
      else if (s.marker == 3) spec.Marker = ImPlotMarker_Square;

      if (s.marker > 0) {
        spec.MarkerSize = 5.0f;
        spec.FillColor = s.color;
      }

      ImPlot::PlotLine(s.name.c_str(), s.x.data(), s.y.data(), static_cast<int>(s.x.size()), spec);
    }

    // Plot intersection points as highlighted red markers
    if (showIntersections && !intersections_.empty()) {
      std::vector<double> ix(intersections_.size()), iy(intersections_.size());
      for (size_t i = 0; i < intersections_.size(); ++i) {
        ix[i] = intersections_[i].x;
        iy[i] = intersections_[i].y;
      }
      ImPlotSpec spec;
      spec.Marker = ImPlotMarker_Circle;
      spec.MarkerSize = 7.0f;
      spec.FillColor = ImVec4(1.0f, 0.20f, 0.20f, 1.0f);
      spec.LineWeight = 2.0f;
      spec.MarkerLineColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
      ImPlot::PlotScatter("Intersections", ix.data(), iy.data(), static_cast<int>(ix.size()), spec);
    }

    // Only drop a Data Tip when user clicks and RELEASES without dragging
    ImVec2 dragDelta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
    float dragDist = std::sqrt(dragDelta.x * dragDelta.x + dragDelta.y * dragDelta.y);
    if (ImPlot::IsPlotHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Left) && dragDist < 4.0f) {
      ImPlotPoint mousePt = ImPlot::GetPlotMousePos();

      // Check click near intersection point first
      bool foundIntersection = false;
      for (const auto& ip : intersections_) {
        double distSq = (ip.x - mousePt.x) * (ip.x - mousePt.x) + (ip.y - mousePt.y) * (ip.y - mousePt.y);
        if (distSq < 0.08 * 0.08) {
          activeTips_.push_back({ip.x, ip.y, "Intersection: " + ip.label, true});
          foundIntersection = true;
          break;
        }
      }

      // If not on intersection, check near any curve data point
      if (!foundIntersection) {
        double bestDistSq = 0.08 * 0.08;
        DataTip candidate;
        bool foundCurve = false;

        for (const auto& s : seriesList_) {
          for (size_t i = 0; i < s.x.size(); ++i) {
            double dSq = (s.x[i] - mousePt.x) * (s.x[i] - mousePt.x) + (s.y[i] - mousePt.y) * (s.y[i] - mousePt.y);
            if (dSq < bestDistSq) {
              bestDistSq = dSq;
              candidate = {s.x[i], s.y[i], s.name, false};
              foundCurve = true;
            }
          }
        }
        if (foundCurve) {
          activeTips_.push_back(candidate);
        }
      }
    }

    // Render active Data Tips
    for (const auto& tip : activeTips_) {
      ImPlotSpec spec;
      spec.Marker = ImPlotMarker_Diamond;
      spec.MarkerSize = 8.0f;
      spec.FillColor = tip.isIntersection ? ImVec4(1.0f, 0.2f, 0.2f, 1.0f)
                                          : ImVec4(0.1f, 0.6f, 1.0f, 1.0f);
      spec.LineWeight = 2.0f;
      spec.MarkerLineColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
      double tx = tip.x, ty = tip.y;
      ImPlot::PlotScatter("##tipmarker", &tx, &ty, 1, spec);

      std::ostringstream ss;
      ss << std::fixed << std::setprecision(4)
         << tip.label << "\nX: " << tip.x << "\nY: " << tip.y;
      ImPlot::Annotation(tip.x, tip.y,
                         tip.isIntersection ? ImVec4(1.0f, 0.9f, 0.9f, 0.95f)
                                            : ImVec4(0.9f, 0.95f, 1.0f, 0.95f),
                         ImVec2(15.0f, -25.0f), true, "%s", ss.str().c_str());
    }

    ImPlot::EndPlot();
  }
  if (!showMinorGrid) {
    ImPlot::PopStyleVar();
  }

  // Frame capture for Video Recording
  if (recorder_.isRecording()) {
    ImGuiIO& io = ImGui::GetIO();
    recorder_.captureFrame(canvasScreenX_, canvasScreenY_, canvasWidth_, canvasHeight_,
                           static_cast<int>(io.DisplaySize.y), io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
    if (!recorder_.isRecording()) {
      showNotification(recorder_.statusMessage());
    }
  }

  // Floating Status Notification Toast
  if (!statusToast_.empty()) {
    auto now = std::chrono::steady_clock::now();
    auto elapsedSec = std::chrono::duration_cast<std::chrono::seconds>(now - toastTime_).count();
    if (elapsedSec < 5) {
      ImDrawList* drawList = ImGui::GetWindowDrawList();
      ImVec2 tSize = ImGui::CalcTextSize(statusToast_.c_str());
      ImVec2 tPos(canvasScreenX_ + canvasWidth_ - tSize.x - 24.0f, canvasScreenY_ + 14.0f);
      drawList->AddRectFilled(ImVec2(tPos.x - 8.0f, tPos.y - 5.0f), ImVec2(tPos.x + tSize.x + 8.0f, tPos.y + tSize.y + 5.0f),
                              IM_COL32(18, 24, 34, 235), 4.0f);
      drawList->AddRect(ImVec2(tPos.x - 8.0f, tPos.y - 5.0f), ImVec2(tPos.x + tSize.x + 8.0f, tPos.y + tSize.y + 5.0f),
                        IM_COL32(60, 210, 120, 240), 4.0f, 0, 1.2f);
      drawList->AddText(tPos, IM_COL32(80, 245, 145, 255), statusToast_.c_str());
    } else {
      statusToast_.clear();
    }
  }

  ImGui::End();
}

} // namespace openmat::ide
