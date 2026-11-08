#include "plot2d.hpp"
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace openmat::ide {

namespace {

// Standard MATLAB 7-color cycle
const ImVec4 MATLAB_COLORS[] = {
    ImVec4(0.000f, 0.447f, 0.741f, 1.0f), // Blue
    ImVec4(0.850f, 0.325f, 0.098f, 1.0f), // Orange
    ImVec4(0.929f, 0.694f, 0.125f, 1.0f), // Yellow
    ImVec4(0.494f, 0.184f, 0.556f, 1.0f), // Purple
    ImVec4(0.466f, 0.674f, 0.188f, 1.0f), // Green
    ImVec4(0.301f, 0.745f, 0.933f, 1.0f), // Cyan
    ImVec4(0.635f, 0.078f, 0.184f, 1.0f)  // Dark Red
};

} // namespace

Plot2D::Plot2D() {
  clear();
}

void Plot2D::clear() {
  seriesList_.clear();
  intersections_.clear();
  activeTips_.clear();
  selectedSeriesIdx_ = 0;
}

void Plot2D::addSeries(const std::string& name, const std::vector<double>& x, const std::vector<double>& y,
                       float thickness) {
  if (x.empty() || x.size() != y.size()) return;

  for (auto& s : seriesList_) {
    if (s.name == name) {
      s.x = x;
      s.y = y;
      s.thickness = thickness > 0.0f ? thickness : defaultThickness;
      recomputeIntersections();
      return;
    }
  }

  Series2D s;
  s.name = name;
  s.x = x;
  s.y = y;
  s.thickness = thickness > 0.0f ? thickness : defaultThickness;

  // Assign distinct MATLAB color
  size_t colIdx = seriesList_.size() % 7;
  s.color = MATLAB_COLORS[colIdx];

  seriesList_.push_back(s);
  recomputeIntersections();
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
  for (size_t i = 0; i + 1 < s1.x.size(); ++i) {
    double x1 = s1.x[i], y1 = s1.y[i];
    double x2 = s1.x[i + 1], y2 = s1.y[i + 1];

    for (size_t j = 0; j + 1 < s2.x.size(); ++j) {
      double x3 = s2.x[j], y3 = s2.y[j];
      double x4 = s2.x[j + 1], y4 = s2.y[j + 1];

      if (std::max(x1, x2) < std::min(x3, x4) || std::min(x1, x2) > std::max(x3, x4) ||
          std::max(y1, y2) < std::min(y3, y4) || std::min(y1, y2) > std::max(y3, y4)) {
        continue;
      }

      double denom = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4);
      if (std::abs(denom) < 1e-12) continue;

      double t = ((x1 - x3) * (y3 - y4) - (y1 - y3) * (x3 - x4)) / denom;
      double u = -((x1 - x2) * (y1 - y3) - (y1 - y2) * (x1 - x3)) / denom;

      if (t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0) {
        double ix = x1 + t * (x2 - x1);
        double iy = y1 + t * (y2 - y1);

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

  // Toolbar
  ImGui::SetNextItemWidth(100.0f);
  if (ImGui::SliderFloat("Width", &defaultThickness, 1.0f, 8.0f, "%.1f px")) {
    for (auto& s : seriesList_) {
      s.thickness = defaultThickness;
    }
  }
  ImGui::SameLine();
  ImGui::Checkbox("Intersections", &showIntersections);
  ImGui::SameLine();
  if (ImGui::Button("Clear Tips")) {
    activeTips_.clear();
  }
  ImGui::SameLine();
  if (ImGui::Button(showFormatPanel ? "Hide Format" : "Format Lines")) {
    showFormatPanel = !showFormatPanel;
  }
  ImGui::SameLine();
  ImGui::TextDisabled("| Click curve / intersection to pin Data Tip");

  // Optional Line Formatting & Customization Panel
  if (showFormatPanel && !seriesList_.empty()) {
    ImGui::Separator();
    ImGui::Text("Line Formatting:");
    ImGui::SameLine();

    std::vector<const char*> names;
    for (const auto& s : seriesList_) names.push_back(s.name.c_str());

    ImGui::SetNextItemWidth(110.0f);
    ImGui::Combo("Series", &selectedSeriesIdx_, names.data(), static_cast<int>(names.size()));

    if (selectedSeriesIdx_ >= 0 && selectedSeriesIdx_ < static_cast<int>(seriesList_.size())) {
      auto& curSeries = seriesList_[selectedSeriesIdx_];
      ImGui::SameLine();
      ImGui::SetNextItemWidth(100.0f);
      ImGui::ColorEdit3("Color", (float*)&curSeries.color, ImGuiColorEditFlags_NoInputs);
      ImGui::SameLine();
      ImGui::SetNextItemWidth(80.0f);
      ImGui::SliderFloat("Thickness", &curSeries.thickness, 1.0f, 8.0f, "%.1f");
      ImGui::SameLine();
      ImGui::SetNextItemWidth(90.0f);
      const char* markers[] = {"No Marker", "Circle", "Diamond", "Square"};
      ImGui::Combo("Marker", &curSeries.marker, markers, 4);
    }
  }

  ImGui::Separator();

  // Interactive ImPlot Canvas
  if (ImPlot::BeginPlot("##Plot2DCanvas", ImVec2(-1, -1))) {
    ImPlot::SetupAxes("X", "Y");
    ImPlot::SetupAxesLimits(-0.5, 7.0, -1.5, 1.5, ImPlotCond_Once);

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
      spec.FillColor = ImVec4(1.0f, 0.15f, 0.15f, 1.0f);
      spec.LineWeight = 2.0f;
      spec.MarkerLineColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
      ImPlot::PlotScatter("Intersections", ix.data(), iy.data(), static_cast<int>(ix.size()), spec);
    }

    // Check for user click to place Data Tip
    if (ImPlot::IsPlotHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      ImPlotPoint mousePt = ImPlot::GetPlotMousePos();

      // Check click near intersection point first
      bool foundIntersection = false;
      for (const auto& ip : intersections_) {
        double distSq = (ip.x - mousePt.x) * (ip.x - mousePt.x) + (ip.y - mousePt.y) * (ip.y - mousePt.y);
        if (distSq < 0.06 * 0.06) {
          activeTips_.push_back({ip.x, ip.y, "Intersection: " + ip.label, true});
          foundIntersection = true;
          break;
        }
      }

      // If not on intersection, check near any curve data point
      if (!foundIntersection) {
        double bestDistSq = 0.05 * 0.05;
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
      spec.FillColor = tip.isIntersection ? ImVec4(1.0f, 0.1f, 0.1f, 1.0f)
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

  ImGui::End();
}

} // namespace openmat::ide
