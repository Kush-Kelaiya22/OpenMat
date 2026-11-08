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
  ImPlotInputMap& map = ImPlot::GetInputMap();
  map.Pan = ImGuiMouseButton_Left;
  map.Fit = ImGuiMouseButton_Left;
  map.Select = ImGuiMouseButton_Right;
  map.ZoomMod = ImGuiMod_None;
  map.ZoomRate = 0.15f;
}

void Plot2D::clear() {
  seriesList_.clear();
  seriesList_.shrink_to_fit();
  intersections_.clear();
  intersections_.shrink_to_fit();
  activeTips_.clear();
  activeTips_.shrink_to_fit();
  selectedSeriesIdx_ = 0;
}

void Plot2D::addSeries(const std::string& name, const std::vector<double>& x, const std::vector<double>& y,
                       float thickness) {
  Series2D s;
  s.name = name;
  s.x = x;
  s.y = y;
  s.thickness = thickness > 0.0f ? thickness : defaultThickness;

  size_t colorIdx = seriesList_.size() % 7;
  s.color = MATLAB_COLORS[colorIdx];

  seriesList_.push_back(s);
  recomputeIntersections();
  needResetView_ = true;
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

void Plot2D::render(const char* title, bool* p_open) {
  ImGui::Begin(title, p_open);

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
  if (ImGui::Button("Reset View")) {
    resetView();
  }
  responsiveSameLine(90.0f);
  if (ImGui::Button("Zoom In (+)")) {
    zoomBy(1.25f);
  }
  responsiveSameLine(95.0f);
  if (ImGui::Button("Zoom Out (-)")) {
    zoomBy(0.80f);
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
  responsiveSameLine(100.0f);
  if (ImGui::Button(showFormatPanel ? "Hide Format" : "Format Lines")) {
    showFormatPanel = !showFormatPanel;
  }
  if (ImGui::GetContentRegionAvail().x > 260.0f) {
    ImGui::SameLine();
    ImGui::TextDisabled("| Drag LMB: Pan | Wheel: Zoom");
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
    ImPlotAxisFlags xFlags = showGrid ? ImPlotAxisFlags_None : ImPlotAxisFlags_NoGridLines;
    ImPlotAxisFlags yFlags = showGrid ? ImPlotAxisFlags_None : ImPlotAxisFlags_NoGridLines;

    ImPlot::SetupAxis(ImAxis_X1, "X", xFlags);
    ImPlot::SetupAxis(ImAxis_Y1, "Y", yFlags);

    if (needResetView_ && !seriesList_.empty()) {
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

  ImGui::End();
}

} // namespace openmat::ide
