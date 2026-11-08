#include "plot2d.hpp"
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace openmat::ide {

Plot2D::Plot2D() {
  clear();
}

void Plot2D::clear() {
  seriesList_.clear();
  intersections_.clear();
  activeTips_.clear();
}

void Plot2D::addSeries(const std::string& name, const std::vector<double>& x, const std::vector<double>& y,
                       float thickness) {
  if (x.empty() || x.size() != y.size()) return;

  // Replace if exists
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
  // Segment-by-segment intersection
  for (size_t i = 0; i + 1 < s1.x.size(); ++i) {
    double x1 = s1.x[i], y1 = s1.y[i];
    double x2 = s1.x[i + 1], y2 = s1.y[i + 1];

    for (size_t j = 0; j + 1 < s2.x.size(); ++j) {
      double x3 = s2.x[j], y3 = s2.y[j];
      double x4 = s2.x[j + 1], y4 = s2.y[j + 1];

      // Bounding box quick reject
      if (std::max(x1, x2) < std::min(x3, x4) || std::min(x1, x2) > std::max(x3, x4) ||
          std::max(y1, y2) < std::min(y3, y4) || std::min(y1, y2) > std::max(y3, y4)) {
        continue;
      }

      double denom = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4);
      if (std::abs(denom) < 1e-12) continue; // parallel

      double t = ((x1 - x3) * (y3 - y4) - (y1 - y3) * (x3 - x4)) / denom;
      double u = -((x1 - x2) * (y1 - y3) - (y1 - y2) * (x1 - x3)) / denom;

      if (t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0) {
        double ix = x1 + t * (x2 - x1);
        double iy = y1 + t * (y2 - y1);

        // Deduplicate very close intersection points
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
    ImGui::TextDisabled("No 2D plot data. Use 'plot(x, y)' in the Command Window to visualize data.");
    ImGui::End();
    return;
  }

  // Toolbar
  ImGui::SetNextItemWidth(120.0f);
  if (ImGui::SliderFloat("Line Width", &defaultThickness, 1.0f, 6.0f, "%.1f px")) {
    for (auto& s : seriesList_) {
      s.thickness = defaultThickness;
    }
  }
  ImGui::SameLine();
  ImGui::Checkbox("Show Intersections", &showIntersections);
  ImGui::SameLine();
  if (ImGui::Button("Clear Data Tips")) {
    activeTips_.clear();
  }
  ImGui::SameLine();
  ImGui::TextDisabled("| Click curve or intersection to drop Data Tip");

  ImGui::Separator();

  // Interactive ImPlot canvas
  if (ImPlot::BeginPlot("##Plot2DCanvas", ImVec2(-1, -1))) {
    ImPlot::SetupAxes("X", "Y");
    ImPlot::SetupAxesLimits(-0.5, 7.0, -1.5, 1.5, ImPlotCond_Once);

    // Plot each series with configurable line thickness
    for (const auto& s : seriesList_) {
      ImPlotSpec spec;
      spec.LineWeight = s.thickness;
      ImPlot::PlotLine(s.name.c_str(), s.x.data(), s.y.data(), static_cast<int>(s.x.size()), spec);
    }

    // Plot intersection points as prominent markers
    if (showIntersections && !intersections_.empty()) {
      std::vector<double> ix(intersections_.size()), iy(intersections_.size());
      for (size_t i = 0; i < intersections_.size(); ++i) {
        ix[i] = intersections_[i].x;
        iy[i] = intersections_[i].y;
      }
      ImPlotSpec spec;
      spec.Marker = ImPlotMarker_Circle;
      spec.MarkerSize = 6.0f;
      spec.FillColor = ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
      spec.LineWeight = 2.0f;
      spec.MarkerLineColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
      ImPlot::PlotScatter("Intersections", ix.data(), iy.data(), static_cast<int>(ix.size()), spec);
    }

    // Check for user click to place Data Tip
    if (ImPlot::IsPlotHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      ImPlotPoint mousePt = ImPlot::GetPlotMousePos();

      // Check click near an intersection point first
      bool foundIntersection = false;
      for (const auto& ip : intersections_) {
        double distSq = (ip.x - mousePt.x) * (ip.x - mousePt.x) + (ip.y - mousePt.y) * (ip.y - mousePt.y);
        if (distSq < 0.05 * 0.05) {
          activeTips_.push_back({ip.x, ip.y, "Intersection: " + ip.label, true});
          foundIntersection = true;
          break;
        }
      }

      // If not on intersection, check near any curve data point
      if (!foundIntersection) {
        double bestDistSq = 0.04 * 0.04;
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

      // Data tip annotation box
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
