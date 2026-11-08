#include "plot3d.hpp"
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace openmat::ide {

namespace {
constexpr float PI_F = 3.1415926535f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;
} // namespace

Plot3D::Plot3D() {
  resetView();
}

void Plot3D::resetView() {
  azimuth = -37.5f;
  elevation = 30.0f;
  zoom = 1.0f;
  pan = ImVec2(0.0f, 0.0f);
  showDataTip_ = false;
}

void Plot3D::setSurface(const SurfaceData& data) {
  surface_ = data;
  showDataTip_ = false;
}

void Plot3D::generatePeaks(size_t n) {
  if (n < 2) n = 35;
  surface_.title = "surf(peaks)";
  surface_.rows = n;
  surface_.cols = n;
  surface_.X.resize(n * n);
  surface_.Y.resize(n * n);
  surface_.Z.resize(n * n);

  double minVal = 1e9, maxVal = -1e9;
  double step = 6.0 / (n - 1);

  for (size_t r = 0; r < n; ++r) {
    double y = -3.0 + r * step;
    for (size_t c = 0; c < n; ++c) {
      double x = -3.0 + c * step;
      size_t idx = r * n + c;
      surface_.X[idx] = x;
      surface_.Y[idx] = y;

      // MATLAB peaks function formula
      double z = 3.0 * (1.0 - x) * (1.0 - x) * std::exp(-x * x - (y + 1.0) * (y + 1.0))
               - 10.0 * (x / 5.0 - x * x * x - y * y * y * y * y) * std::exp(-x * x - y * y)
               - (1.0 / 3.0) * std::exp(-(x + 1.0) * (x + 1.0) - y * y);

      surface_.Z[idx] = z;
      minVal = std::min(minVal, z);
      maxVal = std::max(maxVal, z);
    }
  }

  surface_.minZ = minVal;
  surface_.maxZ = maxVal;
  showDataTip_ = false;
}

ImU32 Plot3D::getColorForHeight(double t) const {
  t = std::clamp(t, 0.0, 1.0);
  float r = 0, g = 0, b = 0;

  switch (colormap) {
    case Colormap::Jet: {
      r = std::clamp(1.5f - std::abs(4.0f * (float)t - 3.0f), 0.0f, 1.0f);
      g = std::clamp(1.5f - std::abs(4.0f * (float)t - 2.0f), 0.0f, 1.0f);
      b = std::clamp(1.5f - std::abs(4.0f * (float)t - 1.0f), 0.0f, 1.0f);
      break;
    }
    case Colormap::Hot: {
      r = std::clamp(3.0f * (float)t, 0.0f, 1.0f);
      g = std::clamp(3.0f * (float)t - 1.0f, 0.0f, 1.0f);
      b = std::clamp(3.0f * (float)t - 2.0f, 0.0f, 1.0f);
      break;
    }
    case Colormap::Viridis: {
      r = (float)(0.267 + 0.65 * t);
      g = (float)(0.004 + 0.9 * t);
      b = (float)(0.329 + 0.2 * (1.0 - t));
      break;
    }
    case Colormap::Parula:
    default: {
      // MATLAB Parula approximation: blue -> teal -> yellow
      if (t < 0.33) {
        float f = (float)(t / 0.33);
        r = 0.208f * (1.0f - f) + 0.165f * f;
        g = 0.166f * (1.0f - f) + 0.584f * f;
        b = 0.529f * (1.0f - f) + 0.706f * f;
      } else if (t < 0.66) {
        float f = (float)((t - 0.33) / 0.33);
        r = 0.165f * (1.0f - f) + 0.561f * f;
        g = 0.584f * (1.0f - f) + 0.765f * f;
        b = 0.706f * (1.0f - f) + 0.263f * f;
      } else {
        float f = (float)((t - 0.66) / 0.34);
        r = 0.561f * (1.0f - f) + 0.976f * f;
        g = 0.765f * (1.0f - f) + 0.983f * f;
        b = 0.263f * (1.0f - f) + 0.080f * f;
      }
      break;
    }
  }

  return IM_COL32((int)(r * 255.0f), (int)(g * 255.0f), (int)(b * 255.0f), 255);
}

ImVec2 Plot3D::project(float x, float y, float z, ImVec2 center, float scale) const {
  float az = azimuth * DEG_TO_RAD;
  float el = elevation * DEG_TO_RAD;

  // Rotation around Z by azimuth
  float x1 = x * std::cos(az) - y * std::sin(az);
  float y1 = x * std::sin(az) + y * std::cos(az);
  float z1 = z;

  // Rotation around X by elevation
  float x2 = x1;
  float y2 = y1 * std::cos(el) - z1 * std::sin(el);
  float z2 = y1 * std::sin(el) + z1 * std::cos(el);
  (void)z2;

  // Project to screen
  return ImVec2(center.x + (x2 * scale) + pan.x, center.y - (y2 * scale) + pan.y);
}

void Plot3D::render(const char* title, bool* p_open) {
  ImGui::Begin(title, p_open);

  if (!hasData()) {
    ImGui::TextDisabled("No 3D surface loaded. Type 'surf(peaks)' in the Command Window to generate.");
    ImGui::End();
    return;
  }

  // Toolbar
  if (ImGui::Button("Reset View")) {
    resetView();
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(100.0f);
  int currentMode = static_cast<int>(mode);
  const char* modeNames[] = {"Surface", "Wireframe", "Points"};
  if (ImGui::Combo("##Mode", &currentMode, modeNames, 3)) {
    mode = static_cast<Plot3DMode>(currentMode);
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(100.0f);
  int currentCmap = static_cast<int>(colormap);
  const char* cmapNames[] = {"Parula", "Jet", "Viridis", "Hot"};
  if (ImGui::Combo("##Colormap", &currentCmap, cmapNames, 4)) {
    colormap = static_cast<Colormap>(currentCmap);
  }
  ImGui::SameLine();
  ImGui::TextDisabled("Az: %.1f deg  El: %.1f deg  Zoom: %.2fx", azimuth, elevation, zoom);

  ImGui::Separator();

  // Canvas area
  ImVec2 canvasPos = ImGui::GetCursorScreenPos();
  ImVec2 canvasSize = ImGui::GetContentRegionAvail();
  if (canvasSize.x < 50.0f || canvasSize.y < 50.0f) {
    ImGui::End();
    return;
  }

  ImDrawList* drawList = ImGui::GetWindowDrawList();
  drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y),
                          IM_COL32(248, 248, 250, 255));
  drawList->AddRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y),
                    IM_COL32(200, 200, 205, 255));

  ImGui::InvisibleButton("3d_canvas", canvasSize);
  bool isHovered = ImGui::IsItemHovered();
  ImVec2 mousePos = ImGui::GetMousePos();

  // Mouse interaction: Rotate, Zoom, Pan
  if (isHovered) {
    float wheel = ImGui::GetIO().MouseWheel;
    if (wheel != 0.0f) {
      zoom *= (wheel > 0 ? 1.15f : 0.85f);
      zoom = std::clamp(zoom, 0.2f, 10.0f);
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      isDragging_ = true;
      lastMousePos_ = mousePos;

      // Check click near vertex for 3D Data Cursor inspection
      float bestDistSq = 16.0f * 16.0f;
      bool foundTip = false;
      ImVec2 center(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
      float scale = std::min(canvasSize.x, canvasSize.y) * 0.12f * zoom;

      for (size_t r = 0; r < surface_.rows; ++r) {
        for (size_t c = 0; c < surface_.cols; ++c) {
          size_t idx = r * surface_.cols + c;
          float x = (float)surface_.X[idx];
          float y = (float)surface_.Y[idx];
          float z = (float)surface_.Z[idx];
          ImVec2 pt = project(x, y, z, center, scale);
          float dSq = (pt.x - mousePos.x) * (pt.x - mousePos.x) + (pt.y - mousePos.y) * (pt.y - mousePos.y);
          if (dSq < bestDistSq) {
            bestDistSq = dSq;
            tipX_ = x;
            tipY_ = y;
            tipZ_ = z;
            tipScreenPos_ = pt;
            foundTip = true;
          }
        }
      }
      if (foundTip) {
        showDataTip_ = true;
      }
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
      isPanning_ = true;
      lastMousePos_ = mousePos;
    }
  }

  if (isDragging_) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      ImVec2 delta = ImVec2(mousePos.x - lastMousePos_.x, mousePos.y - lastMousePos_.y);
      azimuth += delta.x * 0.6f;
      elevation += delta.y * 0.6f;
      elevation = std::clamp(elevation, -89.0f, 89.0f);
      while (azimuth > 180.0f) azimuth -= 360.0f;
      while (azimuth < -180.0f) azimuth += 360.0f;
      lastMousePos_ = mousePos;
    } else {
      isDragging_ = false;
    }
  }

  if (isPanning_) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Middle) || ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
      ImVec2 delta = ImVec2(mousePos.x - lastMousePos_.x, mousePos.y - lastMousePos_.y);
      pan.x += delta.x;
      pan.y += delta.y;
      lastMousePos_ = mousePos;
    } else {
      isPanning_ = false;
    }
  }

  // Draw 3D surface
  ImVec2 center(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
  float scale = std::min(canvasSize.x, canvasSize.y) * 0.12f * zoom;
  double zSpan = (surface_.maxZ - surface_.minZ);
  if (zSpan <= 0.0) zSpan = 1.0;

  size_t R = surface_.rows;
  size_t C = surface_.cols;

  // Collect and depth-sort quads
  struct Quad3D {
    ImVec2 p0, p1, p2, p3;
    float depth;
    ImU32 color;
  };

  float az = azimuth * DEG_TO_RAD;
  float el = elevation * DEG_TO_RAD;

  std::vector<Quad3D> quads;
  quads.reserve((R - 1) * (C - 1));

  for (size_t r = 0; r + 1 < R; ++r) {
    for (size_t c = 0; c + 1 < C; ++c) {
      size_t i00 = r * C + c;
      size_t i01 = r * C + (c + 1);
      size_t i11 = (r + 1) * C + (c + 1);
      size_t i10 = (r + 1) * C + c;

      float x0 = (float)surface_.X[i00], y0 = (float)surface_.Y[i00], z0 = (float)surface_.Z[i00];
      float x1 = (float)surface_.X[i01], y1 = (float)surface_.Y[i01], z1 = (float)surface_.Z[i01];
      float x2 = (float)surface_.X[i11], y2 = (float)surface_.Y[i11], z2 = (float)surface_.Z[i11];
      float x3 = (float)surface_.X[i10], y3 = (float)surface_.Y[i10], z3 = (float)surface_.Z[i10];

      // Depth is camera-distance along view ray
      float avgX = (x0 + x1 + x2 + x3) * 0.25f;
      float avgY = (y0 + y1 + y2 + y3) * 0.25f;
      float avgZ = (z0 + z1 + z2 + z3) * 0.25f;
      float depth = avgX * std::sin(az) * std::sin(el) + avgY * std::cos(az) * std::sin(el) + avgZ * std::cos(el);

      double avgNormZ = ((surface_.Z[i00] + surface_.Z[i01] + surface_.Z[i11] + surface_.Z[i10]) * 0.25 - surface_.minZ) / zSpan;

      Quad3D q;
      q.p0 = project(x0, y0, z0, center, scale);
      q.p1 = project(x1, y1, z1, center, scale);
      q.p2 = project(x2, y2, z2, center, scale);
      q.p3 = project(x3, y3, z3, center, scale);
      q.depth = depth;
      q.color = getColorForHeight(avgNormZ);
      quads.push_back(q);
    }
  }

  // Painter's algorithm: sort from back to front
  std::sort(quads.begin(), quads.end(), [](const Quad3D& a, const Quad3D& b) {
    return a.depth < b.depth;
  });

  for (const auto& q : quads) {
    if (mode == Plot3DMode::Surface) {
      drawList->AddQuadFilled(q.p0, q.p1, q.p2, q.p3, q.color);
      // Subtle grid line
      drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, IM_COL32(40, 40, 40, 60), 0.8f);
    } else if (mode == Plot3DMode::Wireframe) {
      drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, q.color, lineWidth);
    }
  }

  // Data tip overlay in 3D
  if (showDataTip_) {
    tipScreenPos_ = project(tipX_, tipY_, tipZ_, center, scale);
    drawList->AddCircleFilled(tipScreenPos_, 5.0f, IM_COL32(230, 40, 40, 255));
    drawList->AddCircle(tipScreenPos_, 7.0f, IM_COL32(255, 255, 255, 255), 0, 2.0f);

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3)
       << "X: " << tipX_ << "\nY: " << tipY_ << "\nZ: " << tipZ_;
    std::string tipText = ss.str();

    ImVec2 boxPos(tipScreenPos_.x + 12.0f, tipScreenPos_.y - 35.0f);
    ImVec2 boxSize(85.0f, 50.0f);
    drawList->AddRectFilled(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y),
                            IM_COL32(255, 255, 220, 240), 4.0f);
    drawList->AddRect(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y),
                      IM_COL32(100, 100, 100, 200), 4.0f);
    drawList->AddText(ImVec2(boxPos.x + 6.0f, boxPos.y + 4.0f), IM_COL32(20, 20, 20, 255), tipText.c_str());
  }

  ImGui::End();
}

} // namespace openmat::ide
