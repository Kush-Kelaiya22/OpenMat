#include "plot3d.hpp"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace openmat::ide {

namespace {

constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.0f;

} // namespace

Plot3D::Plot3D() {
  resetView();
}

void Plot3D::resetView() {
  azimuth = -37.5f;
  elevation = 30.0f;
  zoom = 1.0f;
  pan = ImVec2(0.0f, 0.0f);
  rotAngleX = 0.0f;
  rotAngleY = 0.0f;
  rotAngleZ = 0.0f;
  showDataTip_ = false;
}

void Plot3D::setSurface(const SurfaceData& data) {
  surface_ = data;
  showDataTip_ = false;
}

void Plot3D::addCurve(const std::string& name, const std::vector<double>& x,
                      const std::vector<double>& y, const std::vector<double>& z) {
  Curve3D c;
  c.name = name;
  c.x = x;
  c.y = y;
  c.z = z;

  static const ImVec4 CURVE_COLORS[5] = {
      ImVec4(0.0f, 0.45f, 0.85f, 1.0f),
      ImVec4(0.85f, 0.32f, 0.1f, 1.0f),
      ImVec4(0.2f, 0.7f, 0.3f, 1.0f),
      ImVec4(0.9f, 0.6f, 0.0f, 1.0f),
      ImVec4(0.6f, 0.2f, 0.8f, 1.0f)
  };
  c.color = CURVE_COLORS[curves_.size() % 5];
  curves_.push_back(c);
}

void Plot3D::addVector(const std::string& name, float u, float v, float w, float ox, float oy, float oz) {
  ArrowVector3D vec;
  vec.name = name;
  vec.u = u; vec.v = v; vec.w = w;
  vec.ox = ox; vec.oy = oy; vec.oz = oz;
  vectors_.push_back(vec);
}

void Plot3D::clearCurves() {
  curves_.clear();
}

void Plot3D::clearVectors() {
  vectors_.clear();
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

  return IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), 255);
}

ImVec2 Plot3D::project(float x, float y, float z, ImVec2 center, float scale) const {
  // 1. Apply local object rotations if active
  if (rotAngleX != 0.0f || rotAngleY != 0.0f || rotAngleZ != 0.0f) {
    float rx = rotAngleX * DEG_TO_RAD;
    float ry = rotAngleY * DEG_TO_RAD;
    float rz = rotAngleZ * DEG_TO_RAD;

    // Rot X
    float y1 = y * std::cos(rx) - z * std::sin(rx);
    float z1 = y * std::sin(rx) + z * std::cos(rx);
    y = y1; z = z1;

    // Rot Y
    float x2 = x * std::cos(ry) + z * std::sin(ry);
    float z2 = -x * std::sin(ry) + z * std::cos(ry);
    x = x2; z = z2;

    // Rot Z
    float x3 = x * std::cos(rz) - y * std::sin(rz);
    float y3 = x * std::sin(rz) + y * std::cos(rz);
    x = x3; y = y3;
  }

  // 2. Camera View Projection
  float az = azimuth * DEG_TO_RAD;
  float el = elevation * DEG_TO_RAD;

  float cosAz = std::cos(az), sinAz = std::sin(az);
  float cosEl = std::cos(el), sinEl = std::sin(el);

  float camX = -sinAz * x + cosAz * y;
  float camY = -cosAz * sinEl * x - sinAz * sinEl * y + cosEl * z;

  return ImVec2(center.x + pan.x + camX * scale, center.y + pan.y - camY * scale);
}

void Plot3D::drawGridAndBox(ImDrawList* drawList, ImVec2 center, float scale,
                            float minX, float maxX, float minY, float maxY, float minZ, float maxZ) {
  ImU32 gridCol = isDark_ ? IM_COL32(75, 82, 98, 160) : IM_COL32(185, 192, 205, 200);
  ImU32 floorFill = isDark_ ? IM_COL32(28, 30, 36, 120) : IM_COL32(238, 240, 245, 120);
  ImU32 boxCol = isDark_ ? IM_COL32(95, 105, 125, 210) : IM_COL32(150, 160, 175, 220);

  // 1. Draw Subtle Floor Plane at Z = minZ
  ImVec2 f0 = project(minX, minY, minZ, center, scale);
  ImVec2 f1 = project(maxX, minY, minZ, center, scale);
  ImVec2 f2 = project(maxX, maxY, minZ, center, scale);
  ImVec2 f3 = project(minX, maxY, minZ, center, scale);
  drawList->AddQuadFilled(f0, f1, f2, f3, floorFill);

  // 2. Floor Grid Lines
  if (showGrid) {
    const int numDivs = 6;
    for (int i = 0; i <= numDivs; ++i) {
      float t = (float)i / (float)numDivs;
      float gx = minX + t * (maxX - minX);
      float gy = minY + t * (maxY - minY);

      // Line along Y (fixed X)
      ImVec2 p0 = project(gx, minY, minZ, center, scale);
      ImVec2 p1 = project(gx, maxY, minZ, center, scale);
      drawList->AddLine(p0, p1, gridCol, 1.0f);

      // Line along X (fixed Y)
      ImVec2 q0 = project(minX, gy, minZ, center, scale);
      ImVec2 q1 = project(maxX, gy, minZ, center, scale);
      drawList->AddLine(q0, q1, gridCol, 1.0f);
    }
  }

  // 3. Back Walls (MATLAB 3D Box Style)
  if (showBox) {
    // Back wall at Y = maxY
    const int zDivs = 4;
    for (int k = 0; k <= zDivs; ++k) {
      float tz = (float)k / (float)zDivs;
      float gz = minZ + tz * (maxZ - minZ);
      ImVec2 b0 = project(minX, maxY, gz, center, scale);
      ImVec2 b1 = project(maxX, maxY, gz, center, scale);
      drawList->AddLine(b0, b1, gridCol, 1.0f);

      ImVec2 s0 = project(minX, minY, gz, center, scale);
      ImVec2 s1 = project(minX, maxY, gz, center, scale);
      drawList->AddLine(s0, s1, gridCol, 1.0f);
    }

    // 12 Bounding Box Edges
    ImVec2 b000 = project(minX, minY, minZ, center, scale);
    ImVec2 b100 = project(maxX, minY, minZ, center, scale);
    ImVec2 b110 = project(maxX, maxY, minZ, center, scale);
    ImVec2 b010 = project(minX, maxY, minZ, center, scale);

    ImVec2 b001 = project(minX, minY, maxZ, center, scale);
    ImVec2 b101 = project(maxX, minY, maxZ, center, scale);
    ImVec2 b111 = project(maxX, maxY, maxZ, center, scale);
    ImVec2 b011 = project(minX, maxY, maxZ, center, scale);

    // Floor square
    drawList->AddLine(b000, b100, boxCol, 1.2f);
    drawList->AddLine(b100, b110, boxCol, 1.2f);
    drawList->AddLine(b110, b010, boxCol, 1.2f);
    drawList->AddLine(b010, b000, boxCol, 1.2f);

    // Roof square
    drawList->AddLine(b001, b101, boxCol, 1.2f);
    drawList->AddLine(b101, b111, boxCol, 1.2f);
    drawList->AddLine(b111, b011, boxCol, 1.2f);
    drawList->AddLine(b011, b001, boxCol, 1.2f);

    // Pillars
    drawList->AddLine(b000, b001, boxCol, 1.2f);
    drawList->AddLine(b100, b101, boxCol, 1.2f);
    drawList->AddLine(b110, b111, boxCol, 1.2f);
    drawList->AddLine(b010, b011, boxCol, 1.2f);
  }

  // 4. Primary Coordinate Axes Indicators (X, Y, Z with colors)
  float axisLen = (maxX - minX) * 0.25f;
  ImVec2 origin = project(0.0f, 0.0f, minZ, center, scale);
  ImVec2 axX = project(axisLen, 0.0f, minZ, center, scale);
  ImVec2 axY = project(0.0f, axisLen, minZ, center, scale);
  ImVec2 axZ = project(0.0f, 0.0f, minZ + axisLen, center, scale);

  drawList->AddLine(origin, axX, IM_COL32(235, 75, 75, 255), 2.5f);
  drawList->AddText(ImVec2(axX.x + 4.0f, axX.y - 6.0f), IM_COL32(235, 75, 75, 255), "+X");

  drawList->AddLine(origin, axY, IM_COL32(75, 215, 75, 255), 2.5f);
  drawList->AddText(ImVec2(axY.x + 4.0f, axY.y - 6.0f), IM_COL32(75, 215, 75, 255), "+Y");

  drawList->AddLine(origin, axZ, IM_COL32(75, 160, 245, 255), 2.5f);
  drawList->AddText(ImVec2(axZ.x + 4.0f, axZ.y - 6.0f), IM_COL32(75, 160, 245, 255), "+Z");
}

void Plot3D::inspectNearestVertex(ImVec2 mousePos, ImVec2 center, float scale) {
  float bestDistSq = 20.0f * 20.0f;
  bool foundTip = false;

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

  // Check curves as well
  for (const auto& curve : curves_) {
    for (size_t i = 0; i < curve.x.size(); ++i) {
      float x = (float)curve.x[i];
      float y = (float)curve.y[i];
      float z = (float)curve.z[i];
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

void Plot3D::render(const char* title, bool* p_open) {
  ImGui::Begin(title, p_open);

  if (!hasData()) {
    ImGui::TextDisabled("No 3D data loaded. Type 'surf(peaks)' or 'plot3(x, y, z)' in Command Window.");
    ImGui::End();
    return;
  }

  auto responsiveSameLine = [](float nextItemWidth) {
    if (ImGui::GetContentRegionAvail().x >= nextItemWidth + ImGui::GetStyle().ItemSpacing.x + 4.0f) {
      ImGui::SameLine();
    }
  };

  // Navigation & Control Toolbar with responsive wrapping
  if (ImGui::Button("Reset View")) {
    resetView();
  }
  responsiveSameLine(90.0f);
  if (ImGui::Button("Zoom In (+)")) {
    zoom = std::clamp(zoom * 1.25f, 0.15f, 25.0f);
  }
  responsiveSameLine(95.0f);
  if (ImGui::Button("Zoom Out (-)")) {
    zoom = std::clamp(zoom * 0.80f, 0.15f, 25.0f);
  }
  responsiveSameLine(60.0f);
  ImGui::Checkbox("Grid", &showGrid);
  responsiveSameLine(60.0f);
  ImGui::Checkbox("Box", &showBox);
  responsiveSameLine(120.0f);
  if (ImGui::Button(showTransformPanel_ ? "Hide Rotations" : "Transform / Vectors")) {
    showTransformPanel_ = !showTransformPanel_;
  }
  responsiveSameLine(95.0f);
  ImGui::SetNextItemWidth(90.0f);
  int currentMode = static_cast<int>(mode);
  const char* modeNames[] = {"Surface", "Wireframe", "Points"};
  if (ImGui::Combo("##Mode", &currentMode, modeNames, 3)) {
    mode = static_cast<Plot3DMode>(currentMode);
  }
  responsiveSameLine(95.0f);
  ImGui::SetNextItemWidth(90.0f);
  int currentCmap = static_cast<int>(colormap);
  const char* cmapNames[] = {"Parula", "Jet", "Viridis", "Hot"};
  if (ImGui::Combo("##Colormap", &currentCmap, cmapNames, 4)) {
    colormap = static_cast<Colormap>(currentCmap);
  }
  if (ImGui::GetContentRegionAvail().x > 200.0f) {
    ImGui::SameLine();
    ImGui::TextDisabled("Az: %.0f | El: %.0f | Zoom: %.2fx", azimuth, elevation, zoom);
  }

  // Interactive Rotations & Vector Controls Panel with responsive flow
  if (showTransformPanel_) {
    ImGui::Separator();
    ImGui::Text("Object Rotations (Degrees):");
    responsiveSameLine(105.0f);
    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderFloat("Rot X", &rotAngleX, -180.0f, 180.0f, "%.0f");
    responsiveSameLine(105.0f);
    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderFloat("Rot Y", &rotAngleY, -180.0f, 180.0f, "%.0f");
    responsiveSameLine(105.0f);
    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderFloat("Rot Z", &rotAngleZ, -180.0f, 180.0f, "%.0f");

    responsiveSameLine(105.0f);
    if (ImGui::SmallButton("Add XYZ Basis")) {
      addVector("X-axis", 2.0f, 0.0f, 0.0f);
      addVector("Y-axis", 0.0f, 2.0f, 0.0f);
      addVector("Z-axis", 0.0f, 0.0f, 2.0f);
    }
    responsiveSameLine(95.0f);
    if (ImGui::SmallButton("Clear Vectors")) {
      clearVectors();
    }
  }

  ImGui::Separator();

  // 3D Canvas
  ImVec2 canvasPos = ImGui::GetCursorScreenPos();
  ImVec2 canvasSize = ImGui::GetContentRegionAvail();
  if (canvasSize.x < 50.0f) canvasSize.x = 50.0f;
  if (canvasSize.y < 50.0f) canvasSize.y = 50.0f;

  ImDrawList* drawList = ImGui::GetWindowDrawList();

  // Adaptive Dark/Light canvas background
  ImU32 bgCol = isDark_ ? IM_COL32(20, 22, 26, 255) : IM_COL32(245, 246, 248, 255);
  ImU32 borderCol = isDark_ ? IM_COL32(50, 55, 65, 255) : IM_COL32(195, 200, 205, 255);

  drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgCol);
  drawList->AddRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), borderCol);

  // Push clip rect to ensure 3D projection never bleeds over toolbars or neighboring docked windows
  drawList->PushClipRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), true);

  ImGui::InvisibleButton("3d_canvas", canvasSize);
  bool isHovered = ImGui::IsItemHovered();
  ImVec2 mousePos = ImGui::GetMousePos();

  // Center and Scale computation
  ImVec2 center(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
  float scale = std::min(canvasSize.x, canvasSize.y) * 0.12f * zoom;

  // Mouse Interaction: Zoom in/out via Wheel & Click-and-Hold Drag
  if (isHovered) {
    float wheel = ImGui::GetIO().MouseWheel;
    if (wheel != 0.0f) {
      zoom *= (wheel > 0 ? 1.15f : 0.87f);
      zoom = std::clamp(zoom, 0.15f, 25.0f);
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      isDragging_ = true;
      lastMousePos_ = mousePos;
      dragStartPos_ = mousePos;
      totalDragDist_ = 0.0f;
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
      isPanning_ = true;
      lastMousePos_ = mousePos;
    }
  }

  // Click and hold for Drag (Orbit or Pan)
  if (isDragging_) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      ImVec2 delta = ImVec2(mousePos.x - lastMousePos_.x, mousePos.y - lastMousePos_.y);
      totalDragDist_ += std::abs(delta.x) + std::abs(delta.y);

      if (ImGui::GetIO().KeyShift) {
        // Shift + Drag = Pan
        pan.x += delta.x;
        pan.y += delta.y;
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      } else {
        // Drag = Orbit Camera
        azimuth += delta.x * 0.5f;
        elevation += delta.y * 0.5f;
        elevation = std::clamp(elevation, -89.0f, 89.0f);
        while (azimuth > 180.0f) azimuth -= 360.0f;
        while (azimuth < -180.0f) azimuth += 360.0f;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
      }
      lastMousePos_ = mousePos;
    } else {
      isDragging_ = false;
      // If released without significant dragging, trigger Data Tip
      if (totalDragDist_ < 5.0f) {
        inspectNearestVertex(mousePos, center, scale);
      }
    }
  }

  if (isPanning_) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Middle) || ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
      ImVec2 delta = ImVec2(mousePos.x - lastMousePos_.x, mousePos.y - lastMousePos_.y);
      pan.x += delta.x;
      pan.y += delta.y;
      lastMousePos_ = mousePos;
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    } else {
      isPanning_ = false;
    }
  }

  // Compute geometry bounding box
  float minX = -3.0f, maxX = 3.0f, minY = -3.0f, maxY = 3.0f, minZ = -3.0f, maxZ = 3.0f;
  if (surface_.rows > 1 && surface_.cols > 1 && !surface_.X.empty()) {
    minX = (float)*std::min_element(surface_.X.begin(), surface_.X.end());
    maxX = (float)*std::max_element(surface_.X.begin(), surface_.X.end());
    minY = (float)*std::min_element(surface_.Y.begin(), surface_.Y.end());
    maxY = (float)*std::max_element(surface_.Y.begin(), surface_.Y.end());
    minZ = (float)surface_.minZ;
    maxZ = (float)surface_.maxZ;
  }

  // 1. Draw 3D Visible Grid and Bounding Box
  if (showGrid || showBox) {
    drawGridAndBox(drawList, center, scale, minX, maxX, minY, maxY, minZ, maxZ);
  }

  // 2. Draw Surface (if loaded)
  if (surface_.rows > 1 && surface_.cols > 1) {
    double zSpan = (surface_.maxZ - surface_.minZ);
    if (zSpan <= 0.0) zSpan = 1.0;

    size_t R = surface_.rows;
    size_t C = surface_.cols;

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

    std::sort(quads.begin(), quads.end(), [](const Quad3D& a, const Quad3D& b) {
      return a.depth < b.depth;
    });

    ImU32 meshLineCol = isDark_ ? IM_COL32(30, 32, 40, 80) : IM_COL32(60, 60, 60, 80);

    for (const auto& q : quads) {
      if (mode == Plot3DMode::Surface) {
        drawList->AddQuadFilled(q.p0, q.p1, q.p2, q.p3, q.color);
        drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, meshLineCol, 0.8f);
      } else if (mode == Plot3DMode::Wireframe) {
        drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, q.color, lineWidth);
      }
    }
  }

  // 3. Draw 3D Trajectory Curves (plot3)
  for (const auto& curve : curves_) {
    if (curve.x.size() < 2) continue;
    ImU32 col = ImGui::ColorConvertFloat4ToU32(curve.color);

    for (size_t i = 0; i + 1 < curve.x.size(); ++i) {
      ImVec2 p0 = project((float)curve.x[i], (float)curve.y[i], (float)curve.z[i], center, scale);
      ImVec2 p1 = project((float)curve.x[i + 1], (float)curve.y[i + 1], (float)curve.z[i + 1], center, scale);
      drawList->AddLine(p0, p1, col, curve.thickness);
    }
  }

  // 4. Draw 3D Vectors with Arrowheads
  for (const auto& vec : vectors_) {
    ImU32 col = ImGui::ColorConvertFloat4ToU32(vec.color);
    ImVec2 originPt = project(vec.ox, vec.oy, vec.oz, center, scale);
    ImVec2 tipPt = project(vec.ox + vec.u, vec.oy + vec.v, vec.oz + vec.w, center, scale);

    // Vector shaft
    drawList->AddLine(originPt, tipPt, col, 3.0f);

    // Arrowhead
    float dx = tipPt.x - originPt.x;
    float dy = tipPt.y - originPt.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len > 5.0f) {
      float nx = dx / len;
      float ny = dy / len;
      float arrowSize = 10.0f;
      ImVec2 a1(tipPt.x - arrowSize * nx + arrowSize * 0.5f * -ny,
                tipPt.y - arrowSize * ny + arrowSize * 0.5f * nx);
      ImVec2 a2(tipPt.x - arrowSize * nx - arrowSize * 0.5f * -ny,
                tipPt.y - arrowSize * ny - arrowSize * 0.5f * nx);
      drawList->AddTriangleFilled(tipPt, a1, a2, col);
    }

    // Label
    drawList->AddText(ImVec2(tipPt.x + 6.0f, tipPt.y - 6.0f), col, vec.name.c_str());
  }

  // 5. Data Tip in 3D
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

    ImU32 tipBg = isDark_ ? IM_COL32(32, 34, 42, 230) : IM_COL32(255, 255, 220, 240);
    ImU32 tipBorder = isDark_ ? IM_COL32(70, 75, 90, 220) : IM_COL32(100, 100, 100, 200);
    ImU32 tipTextCol = isDark_ ? IM_COL32(230, 235, 245, 255) : IM_COL32(20, 20, 20, 255);

    drawList->AddRectFilled(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y), tipBg, 4.0f);
    drawList->AddRect(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y), tipBorder, 4.0f);
    drawList->AddText(ImVec2(boxPos.x + 6.0f, boxPos.y + 4.0f), tipTextCol, tipText.c_str());
  }

  drawList->PopClipRect();
  ImGui::End();
}

} // namespace openmat::ide
