#include "plot3d.hpp"
#include "ui_helpers.hpp"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <array>
#include <cstdio>

namespace openmat::ide {

namespace {

constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.0f;

double calculateNiceStep(double range, int maxTicks = 6) {
  if (range <= 1e-9) return 1.0;
  double roughStep = range / (double)std::max(1, maxTicks);
  double exponent = std::floor(std::log10(roughStep));
  double fraction = roughStep / std::pow(10.0, exponent);
  double niceFraction;
  if (fraction < 1.5) niceFraction = 1.0;
  else if (fraction < 3.0) niceFraction = 2.0;
  else if (fraction < 7.0) niceFraction = 5.0;
  else niceFraction = 10.0;
  return niceFraction * std::pow(10.0, exponent);
}

} // namespace

Plot3D::Plot3D() {
  colormap = Colormap::Desmos;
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

void Plot3D::zoomIn(float factor) {
  if (factor <= 0.0f) factor = 1.25f;
  zoom = std::clamp(zoom * factor, 0.10f, 50.0f);
}

void Plot3D::zoomOut(float factor) {
  if (factor <= 0.0f) factor = 1.25f;
  zoom = std::clamp(zoom / factor, 0.10f, 50.0f);
}

bool Plot3D::saveImage(const std::string& path) {
  if (canvasWidth_ <= 0.0f || canvasHeight_ <= 0.0f) {
    showNotification("Error: 3D canvas not rendered yet.");
    return false;
  }
  ImGuiIO& io = ImGui::GetIO();
  float scaleX = io.DisplayFramebufferScale.x;
  float scaleY = io.DisplayFramebufferScale.y;
  int winH = static_cast<int>(io.DisplaySize.y);
  bool ok = saveFramebufferToImage(path, canvasScreenX_, canvasScreenY_, canvasWidth_, canvasHeight_, winH, scaleX, scaleY);
  if (ok) {
    showNotification("Saved 3D image: " + path);
  } else {
    showNotification("Failed to save 3D image: " + path);
  }
  return ok;
}

bool Plot3D::startTurntableRecording(const std::string& path, int totalFrames, int fps) {
  if (canvasWidth_ <= 0.0f || canvasHeight_ <= 0.0f) {
    showNotification("Error: 3D canvas not rendered yet.");
    return false;
  }
  ImGuiIO& io = ImGui::GetIO();
  int w = static_cast<int>(canvasWidth_ * io.DisplayFramebufferScale.x);
  int h = static_cast<int>(canvasHeight_ * io.DisplayFramebufferScale.y);
  turntableStartAzimuth_ = azimuth;
  bool ok = recorder_.startTurntable(path, w, h, totalFrames, fps);
  if (ok) {
    showNotification("Rendering 360 Turntable Video (" + std::to_string(totalFrames) + " frames)...");
  } else {
    showNotification("Failed to start turntable video: " + path);
  }
  return ok;
}

bool Plot3D::startLiveRecording(const std::string& path, int fps) {
  if (canvasWidth_ <= 0.0f || canvasHeight_ <= 0.0f) {
    showNotification("Error: 3D canvas not rendered yet.");
    return false;
  }
  ImGuiIO& io = ImGui::GetIO();
  int w = static_cast<int>(canvasWidth_ * io.DisplayFramebufferScale.x);
  int h = static_cast<int>(canvasHeight_ * io.DisplayFramebufferScale.y);
  bool ok = recorder_.startLiveRecording(path, w, h, fps);
  if (ok) {
    showNotification("Started live 3D recording: " + path);
  } else {
    showNotification("Failed to start live recording: " + path);
  }
  return ok;
}

void Plot3D::stopRecording() {
  if (recorder_.isRecording()) {
    recorder_.stop();
    showNotification(recorder_.statusMessage());
  }
}

void Plot3D::showNotification(const std::string& msg) {
  statusToast_ = msg;
  toastTime_ = std::chrono::steady_clock::now();
}

void Plot3D::setSurface(const SurfaceData& data) {
  surface_ = data;
  showDataTip_ = false;
}

void Plot3D::addCurve(const std::string& name, const std::vector<double>& x,
                      const std::vector<double>& y, const std::vector<double>& z) {
  Curve3D c;
  if (name.empty() || name == "Trajectory") {
    c.name = "Curve " + std::to_string(curves_.size() + 1);
  } else {
    c.name = name;
  }
  c.x = x;
  c.y = y;
  c.z = z;

  static const ImVec4 CURVE_COLORS[7] = {
      ImVec4(0.000f, 0.447f, 0.741f, 1.0f), // MATLAB Blue
      ImVec4(0.850f, 0.325f, 0.098f, 1.0f), // MATLAB Red-Orange
      ImVec4(0.929f, 0.694f, 0.125f, 1.0f), // MATLAB Golden Yellow
      ImVec4(0.494f, 0.184f, 0.556f, 1.0f), // MATLAB Purple
      ImVec4(0.466f, 0.674f, 0.188f, 1.0f), // MATLAB Green
      ImVec4(0.301f, 0.745f, 0.933f, 1.0f), // MATLAB Cyan
      ImVec4(0.635f, 0.078f, 0.184f, 1.0f)  // MATLAB Dark Red
  };
  c.color = CURVE_COLORS[curves_.size() % 7];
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
  curves_.shrink_to_fit();
}

void Plot3D::clearVectors() {
  vectors_.clear();
  vectors_.shrink_to_fit();
}

void Plot3D::clearSurface() {
  surface_.rows = 0;
  surface_.cols = 0;
  surface_.X.clear(); surface_.X.shrink_to_fit();
  surface_.Y.clear(); surface_.Y.shrink_to_fit();
  surface_.Z.clear(); surface_.Z.shrink_to_fit();
  quadsCache_.clear(); quadsCache_.shrink_to_fit();
}

void Plot3D::clearAll() {
  clearSurface();
  clearCurves();
  clearVectors();
  showDataTip_ = false;
  isTipPinned_ = false;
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

ImU32 Plot3D::getColorForHeight(double t, float lightingFactor, bool isBackface, float spec) const {
  t = std::clamp(t, 0.0, 1.0);
  float r = 0, g = 0, b = 0;

  switch (colormap) {
    case Colormap::Desmos: {
      // Desmos 3D Signature: Deep Navy -> Royal Blue -> Aqua Cyan -> Mint Emerald
      if (t < 0.5) {
        float f = (float)(t / 0.5);
        r = 0.08f * (1.0f - f) + 0.04f * f;
        g = 0.22f * (1.0f - f) + 0.72f * f;
        b = 0.85f * (1.0f - f) + 0.95f * f;
      } else {
        float f = (float)((t - 0.5) / 0.5);
        r = 0.04f * (1.0f - f) + 0.30f * f;
        g = 0.72f * (1.0f - f) + 0.95f * f;
        b = 0.95f * (1.0f - f) + 0.65f * f;
      }
      break;
    }
    case Colormap::DesmosSunset: {
      // Desmos 3D Sunset: Deep Violet -> Vibrant Coral Pink -> Radiant Amber Gold
      if (t < 0.5) {
        float f = (float)(t / 0.5);
        r = 0.35f * (1.0f - f) + 0.94f * f;
        g = 0.08f * (1.0f - f) + 0.22f * f;
        b = 0.55f * (1.0f - f) + 0.45f * f;
      } else {
        float f = (float)((t - 0.5) / 0.5);
        r = 0.94f * (1.0f - f) + 1.00f * f;
        g = 0.22f * (1.0f - f) + 0.86f * f;
        b = 0.45f * (1.0f - f) + 0.16f * f;
      }
      break;
    }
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
    case Colormap::Cool: {
      r = (float)t;
      g = 1.0f - (float)t;
      b = 1.0f;
      break;
    }
    case Colormap::Plasma: {
      r = (float)(0.05 + 0.95 * std::pow(t, 0.6));
      g = (float)(0.02 + 0.88 * std::pow(t, 1.8));
      b = (float)(0.53 + 0.45 * (1.0 - t));
      break;
    }
    case Colormap::Turbo: {
      float k = (float)t;
      r = std::clamp(0.1357f + k * (4.597f + k * (-42.327f + k * (130.588f + k * (-150.566f + k * 58.137f)))), 0.0f, 1.0f);
      g = std::clamp(0.0914f + k * (2.185f + k * (4.805f + k * (-14.019f + k * (4.212f + k * 4.425f)))), 0.0f, 1.0f);
      b = std::clamp(0.1066f + k * (12.573f + k * (-62.492f + k * (125.659f + k * (-115.688f + k * 35.815f)))), 0.0f, 1.0f);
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

  // Desmos 3D dual-tone: distinct underside shading for back-facing surface normals
  if (dualToneShading && isBackface) {
    r = r * 0.40f + 0.14f;
    g = g * 0.40f + 0.10f;
    b = b * 0.60f + 0.32f;
  }

  r = std::clamp(r * lightingFactor + spec, 0.0f, 1.0f);
  g = std::clamp(g * lightingFactor + spec, 0.0f, 1.0f);
  b = std::clamp(b * lightingFactor + spec, 0.0f, 1.0f);
  int a = std::clamp((int)(surfaceAlpha * 255.0f), 10, 255);

  return IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), a);
}

void Plot3D::transformWorldPoint(float x, float y, float z, float& ox, float& oy, float& oz) const {
  // Apply vertical exaggeration (Z-scale)
  z = z * zScale;

  // Local object rotations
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

  ox = x;
  oy = y;
  oz = z;
}

ImVec2 Plot3D::project(float x, float y, float z, ImVec2 center, float scale) const {
  float wx, wy, wz;
  transformWorldPoint(x, y, z, wx, wy, wz);

  // Camera View Projection
  float az = azimuth * DEG_TO_RAD;
  float el = elevation * DEG_TO_RAD;

  float cosAz = std::cos(az), sinAz = std::sin(az);
  float cosEl = std::cos(el), sinEl = std::sin(el);

  float camX = -sinAz * wx + cosAz * wy;
  float camY = -cosAz * sinEl * wx - sinAz * sinEl * wy + cosEl * wz;

  return ImVec2(center.x + pan.x + camX * scale, center.y + pan.y - camY * scale);
}

void Plot3D::drawBackdropPlanes(ImDrawList* drawList, ImVec2 center, float scale,
                                float minX, float maxX, float minY, float maxY, float minZ, float maxZ) {
  // 1. Camera View Vector in World Space
  float az = azimuth * DEG_TO_RAD;
  float el = elevation * DEG_TO_RAD;

  float cosAz = std::cos(az), sinAz = std::sin(az);
  float cosEl = std::cos(el), sinEl = std::sin(el);

  // View direction pointing from camera eye towards the scene
  float vx = -cosAz * cosEl;
  float vy = -sinAz * cosEl;
  float vz = -sinEl;

  // 2. Select the 3 Back Planes:
  // For each axis, pick the bounding face furthest along camera view direction (in background).
  // When looking at front face, the plane at the far side is selected as backdrop.
  float backX = (vx >= 0.0f) ? maxX : minX;
  float backY = (vy >= 0.0f) ? maxY : minY;
  float backZ = (vz >= 0.0f) ? maxZ : minZ;

  float frontX = (backX == minX) ? maxX : minX;
  float frontY = (backY == minY) ? maxY : minY;
  float frontZ = (backZ == minZ) ? maxZ : minZ;

  float sideL = maxX - minX;
  if (sideL <= 1e-4f) sideL = 1.0f;

  // 3. Dynamic step calculation reflecting current zoom (equal square grid for all 3 planes)
  double commonStep = calculateNiceStep(sideL / (double)std::max(0.1f, zoom), 6);
  double stepX = commonStep;
  double stepY = commonStep;
  double stepZ = commonStep;

  // Palette and Styling
  ImU32 fillXY = isDark_ ? IM_COL32(24, 27, 34, showPlaneFills ? 175 : 0) : IM_COL32(240, 243, 248, showPlaneFills ? 180 : 0);
  ImU32 fillXZ = isDark_ ? IM_COL32(21, 24, 31, showPlaneFills ? 185 : 0) : IM_COL32(234, 238, 244, showPlaneFills ? 190 : 0);
  ImU32 fillYZ = isDark_ ? IM_COL32(19, 22, 28, showPlaneFills ? 195 : 0) : IM_COL32(228, 233, 240, showPlaneFills ? 200 : 0);

  ImU32 borderCol = isDark_ ? IM_COL32(80, 90, 110, 230) : IM_COL32(165, 175, 190, 240);
  ImU32 seamCol   = isDark_ ? IM_COL32(120, 135, 160, 255) : IM_COL32(130, 145, 165, 255);
  ImU32 gridCol   = isDark_ ? IM_COL32(65, 75, 95, 110) : IM_COL32(185, 195, 210, 140);
  ImU32 majorCol  = isDark_ ? IM_COL32(95, 108, 130, 180) : IM_COL32(150, 162, 180, 200);
  ImU32 tickTextCol = isDark_ ? IM_COL32(215, 222, 235, 240) : IM_COL32(40, 45, 55, 240);

  ImU32 axisColX = IM_COL32(240, 75, 75, 255);
  ImU32 axisColY = IM_COL32(50, 205, 80, 255);
  ImU32 axisColZ = IM_COL32(55, 155, 255, 255);

  // 4. Construct the 3 Planes with Depth for Painter's Sorting
  struct PlaneDef {
    int id; // 0 = XY, 1 = XZ, 2 = YZ
    float distFromCam;
  };

  // Center of each plane
  float cXY_x = (minX + maxX) * 0.5f, cXY_y = (minY + maxY) * 0.5f, cXY_z = backZ;
  float cXZ_x = (minX + maxX) * 0.5f, cXZ_y = backY, cXZ_z = (minZ + maxZ) * 0.5f;
  float cYZ_x = backX, cYZ_y = (minY + maxY) * 0.5f, cYZ_z = (minZ + maxZ) * 0.5f;

  float dXY = cXY_x * vx + cXY_y * vy + cXY_z * vz;
  float dXZ = cXZ_x * vx + cXZ_y * vy + cXZ_z * vz;
  float dYZ = cYZ_x * vx + cYZ_y * vy + cYZ_z * vz;

  std::array<PlaneDef, 3> planeOrder = {
    PlaneDef{0, dXY},
    PlaneDef{1, dXZ},
    PlaneDef{2, dYZ}
  };

  // Sort descending: largest distance from camera along view vector (furthest back) drawn first
  std::sort(planeOrder.begin(), planeOrder.end(), [](const PlaneDef& a, const PlaneDef& b) {
    return a.distFromCam > b.distFromCam;
  });

  // Lambda to draw a plane background and its interior mesh
  auto drawPlaneBackgroundAndGrid = [&](int planeId) {
    if (planeId == 0) {
      // -------------------------------------------------------------
      // PLANE 0: XY Plane at z = backZ (Floor or Ceiling)
      // -------------------------------------------------------------
      ImVec2 p0 = project(minX, minY, backZ, center, scale);
      ImVec2 p1 = project(maxX, minY, backZ, center, scale);
      ImVec2 p2 = project(maxX, maxY, backZ, center, scale);
      ImVec2 p3 = project(minX, maxY, backZ, center, scale);

      if (showPlaneFills) {
        drawList->AddQuadFilled(p0, p1, p2, p3, fillXY);
      }
      drawList->AddQuad(p0, p1, p2, p3, borderCol, 1.2f);

      // Grid Lines on XY Plane
      if (showGrid) {
        // Grid lines parallel to Y (fixed X)
        double startX = std::floor(minX / stepX) * stepX;
        double endX = std::ceil(maxX / stepX) * stepX;
        for (double gx = startX; gx <= endX + stepX * 0.01; gx += stepX) {
          if (gx < minX - 1e-4 || gx > maxX + 1e-4) continue;
          bool isZero = (std::abs(gx) < stepX * 0.25);
          ImVec2 a = project((float)gx, minY, backZ, center, scale);
          ImVec2 b = project((float)gx, maxY, backZ, center, scale);
          drawList->AddLine(a, b, isZero ? majorCol : gridCol, isZero ? 1.8f : 1.0f);
        }

        // Grid lines parallel to X (fixed Y)
        double startY = std::floor(minY / stepY) * stepY;
        double endY = std::ceil(maxY / stepY) * stepY;
        for (double gy = startY; gy <= endY + stepY * 0.01; gy += stepY) {
          if (gy < minY - 1e-4 || gy > maxY + 1e-4) continue;
          bool isZero = (std::abs(gy) < stepY * 0.25);
          ImVec2 a = project(minX, (float)gy, backZ, center, scale);
          ImVec2 b = project(maxX, (float)gy, backZ, center, scale);
          drawList->AddLine(a, b, isZero ? majorCol : gridCol, isZero ? 1.8f : 1.0f);
        }
      }

      // Subtle Watermark Badge
      ImVec2 tagPos = project((minX + maxX) * 0.5f, (minY + maxY) * 0.5f, backZ, center, scale);
      drawList->AddText(ImVec2(tagPos.x - 24.0f, tagPos.y - 7.0f),
                        isDark_ ? IM_COL32(130, 140, 160, 50) : IM_COL32(110, 120, 140, 60),
                        "XY Plane");
    }
    else if (planeId == 1) {
      // -------------------------------------------------------------
      // PLANE 1: XZ Plane at y = backY
      // -------------------------------------------------------------
      ImVec2 p0 = project(minX, backY, minZ, center, scale);
      ImVec2 p1 = project(maxX, backY, minZ, center, scale);
      ImVec2 p2 = project(maxX, backY, maxZ, center, scale);
      ImVec2 p3 = project(minX, backY, maxZ, center, scale);

      if (showPlaneFills) {
        drawList->AddQuadFilled(p0, p1, p2, p3, fillXZ);
      }
      drawList->AddQuad(p0, p1, p2, p3, borderCol, 1.2f);

      // Grid Lines on XZ Plane
      if (showGrid) {
        // Grid lines parallel to Z (fixed X)
        double startX = std::floor(minX / stepX) * stepX;
        double endX = std::ceil(maxX / stepX) * stepX;
        for (double gx = startX; gx <= endX + stepX * 0.01; gx += stepX) {
          if (gx < minX - 1e-4 || gx > maxX + 1e-4) continue;
          bool isZero = (std::abs(gx) < stepX * 0.25);
          ImVec2 a = project((float)gx, backY, minZ, center, scale);
          ImVec2 b = project((float)gx, backY, maxZ, center, scale);
          drawList->AddLine(a, b, isZero ? majorCol : gridCol, isZero ? 1.8f : 1.0f);
        }

        // Grid lines parallel to X (fixed Z)
        double startZ = std::floor(minZ / stepZ) * stepZ;
        double endZ = std::ceil(maxZ / stepZ) * stepZ;
        for (double gz = startZ; gz <= endZ + stepZ * 0.01; gz += stepZ) {
          if (gz < minZ - 1e-4 || gz > maxZ + 1e-4) continue;
          bool isZero = (std::abs(gz) < stepZ * 0.25);
          ImVec2 a = project(minX, backY, (float)gz, center, scale);
          ImVec2 b = project(maxX, backY, (float)gz, center, scale);
          drawList->AddLine(a, b, isZero ? majorCol : gridCol, isZero ? 1.8f : 1.0f);
        }
      }

      // Subtle Watermark Badge
      ImVec2 tagPos = project((minX + maxX) * 0.5f, backY, (minZ + maxZ) * 0.5f, center, scale);
      drawList->AddText(ImVec2(tagPos.x - 24.0f, tagPos.y - 7.0f),
                        isDark_ ? IM_COL32(130, 140, 160, 50) : IM_COL32(110, 120, 140, 60),
                        "XZ Plane");
    }
    else if (planeId == 2) {
      // -------------------------------------------------------------
      // PLANE 2: YZ Plane at x = backX
      // -------------------------------------------------------------
      ImVec2 p0 = project(backX, minY, minZ, center, scale);
      ImVec2 p1 = project(backX, maxY, minZ, center, scale);
      ImVec2 p2 = project(backX, maxY, maxZ, center, scale);
      ImVec2 p3 = project(backX, minY, maxZ, center, scale);

      if (showPlaneFills) {
        drawList->AddQuadFilled(p0, p1, p2, p3, fillYZ);
      }
      drawList->AddQuad(p0, p1, p2, p3, borderCol, 1.2f);

      // Grid Lines on YZ Plane
      if (showGrid) {
        // Grid lines parallel to Z (fixed Y)
        double startY = std::floor(minY / stepY) * stepY;
        double endY = std::ceil(maxY / stepY) * stepY;
        for (double gy = startY; gy <= endY + stepY * 0.01; gy += stepY) {
          if (gy < minY - 1e-4 || gy > maxY + 1e-4) continue;
          bool isZero = (std::abs(gy) < stepY * 0.25);
          ImVec2 a = project(backX, (float)gy, minZ, center, scale);
          ImVec2 b = project(backX, (float)gy, maxZ, center, scale);
          drawList->AddLine(a, b, isZero ? majorCol : gridCol, isZero ? 1.8f : 1.0f);
        }

        // Grid lines parallel to Y (fixed Z)
        double startZ = std::floor(minZ / stepZ) * stepZ;
        double endZ = std::ceil(maxZ / stepZ) * stepZ;
        for (double gz = startZ; gz <= endZ + stepZ * 0.01; gz += stepZ) {
          if (gz < minZ - 1e-4 || gz > maxZ + 1e-4) continue;
          bool isZero = (std::abs(gz) < stepZ * 0.25);
          ImVec2 a = project(backX, minY, (float)gz, center, scale);
          ImVec2 b = project(backX, maxY, (float)gz, center, scale);
          drawList->AddLine(a, b, isZero ? majorCol : gridCol, isZero ? 1.8f : 1.0f);
        }
      }

      // Subtle Watermark Badge
      ImVec2 tagPos = project(backX, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f, center, scale);
      drawList->AddText(ImVec2(tagPos.x - 24.0f, tagPos.y - 7.0f),
                        isDark_ ? IM_COL32(130, 140, 160, 50) : IM_COL32(110, 120, 140, 60),
                        "YZ Plane");
    }
  };

  // Draw the 3 planes in back-to-front order
  for (const auto& p : planeOrder) {
    drawPlaneBackgroundAndGrid(p.id);
  }

  // 5. Draw the 3 Interior Back Corner Seams with Enhanced Depth Highlight
  ImVec2 cornerOrigin = project(backX, backY, backZ, center, scale);
  ImVec2 cornerTop    = project(backX, backY, frontZ, center, scale);
  ImVec2 cornerX      = project(frontX, backY, backZ, center, scale);
  ImVec2 cornerY      = project(backX, frontY, backZ, center, scale);

  drawList->AddLine(cornerOrigin, cornerTop, seamCol, 2.0f);
  drawList->AddLine(cornerOrigin, cornerX, seamCol, 2.0f);
  drawList->AddLine(cornerOrigin, cornerY, seamCol, 2.0f);

  // 6. Dynamic Tick Numbering & Axis Indicators along the Outer Perimeter (with screen-space overlap guard)
  if (showPlaneNumbers) {
    char buf[32];
    auto farEnough = [](ImVec2 a, ImVec2 b, float minDist) {
      float dx = a.x - b.x;
      float dy = a.y - b.y;
      return (dx * dx + dy * dy) >= (minDist * minDist);
    };

    // --- X Axis Numbers along front edge of XY plane (at y = frontY, z = backZ) ---
    double startX = std::floor(minX / stepX) * stepX;
    double endX = std::ceil(maxX / stepX) * stepX;
    ImVec2 prevXLabel(-1e9f, -1e9f);
    for (double gx = startX; gx <= endX + stepX * 0.01; gx += stepX) {
      if (gx < minX - 1e-4 || gx > maxX + 1e-4) continue;
      ImVec2 pBase = project((float)gx, frontY, backZ, center, scale);
      float tickSign = (frontY == maxY) ? 1.0f : -1.0f;
      ImVec2 pTick = project((float)gx, frontY + tickSign * 0.03f * sideL, backZ, center, scale);
      drawList->AddLine(pBase, pTick, borderCol, 1.2f);

      if (farEnough(pTick, prevXLabel, 32.0f)) {
        if (std::abs(gx) < 1e-9) std::snprintf(buf, sizeof(buf), "0");
        else if (stepX >= 1.0) std::snprintf(buf, sizeof(buf), "%.0f", gx);
        else if (stepX >= 0.1) std::snprintf(buf, sizeof(buf), "%.1f", gx);
        else std::snprintf(buf, sizeof(buf), "%.2f", gx);
        drawList->AddText(ImVec2(pTick.x - 8.0f, pTick.y + (tickSign > 0 ? 2.0f : -16.0f)), tickTextCol, buf);
        prevXLabel = pTick;
      }
    }
    ImVec2 pXMax = project(maxX, frontY, backZ, center, scale);
    drawList->AddText(ImVec2(pXMax.x + 8.0f, pXMax.y - 7.0f), axisColX, xLabel.empty() ? "+X" : xLabel.c_str());

    // --- Y Axis Numbers along other front edge of XY plane (at x = frontX, z = backZ) ---
    double startY = std::floor(minY / stepY) * stepY;
    double endY = std::ceil(maxY / stepY) * stepY;
    ImVec2 prevYLabel(-1e9f, -1e9f);
    for (double gy = startY; gy <= endY + stepY * 0.01; gy += stepY) {
      if (gy < minY - 1e-4 || gy > maxY + 1e-4) continue;
      ImVec2 pBase = project(frontX, (float)gy, backZ, center, scale);
      float tickSign = (frontX == maxX) ? 1.0f : -1.0f;
      ImVec2 pTick = project(frontX + tickSign * 0.03f * sideL, (float)gy, backZ, center, scale);
      drawList->AddLine(pBase, pTick, borderCol, 1.2f);

      if (farEnough(pTick, prevYLabel, 32.0f)) {
        if (std::abs(gy) < 1e-9) std::snprintf(buf, sizeof(buf), "0");
        else if (stepY >= 1.0) std::snprintf(buf, sizeof(buf), "%.0f", gy);
        else if (stepY >= 0.1) std::snprintf(buf, sizeof(buf), "%.1f", gy);
        else std::snprintf(buf, sizeof(buf), "%.2f", gy);
        drawList->AddText(ImVec2(pTick.x + (tickSign > 0 ? 4.0f : -24.0f), pTick.y - 7.0f), tickTextCol, buf);
        prevYLabel = pTick;
      }
    }
    ImVec2 pYMax = project(frontX, maxY, backZ, center, scale);
    drawList->AddText(ImVec2(pYMax.x + 8.0f, pYMax.y - 7.0f), axisColY, yLabel.empty() ? "+Y" : yLabel.c_str());

    // --- Z Axis Numbers along front vertical edge (at x = frontX, y = backY, z = gz) ---
    double startZ = std::floor(minZ / stepZ) * stepZ;
    double endZ = std::ceil(maxZ / stepZ) * stepZ;
    ImVec2 prevZLabel(-1e9f, -1e9f);
    for (double gz = startZ; gz <= endZ + stepZ * 0.01; gz += stepZ) {
      if (gz < minZ - 1e-4 || gz > maxZ + 1e-4) continue;
      ImVec2 pBase = project(frontX, backY, (float)gz, center, scale);
      float tickSign = (frontX == maxX) ? 1.0f : -1.0f;
      ImVec2 pTick = project(frontX + tickSign * 0.03f * sideL, backY, (float)gz, center, scale);
      drawList->AddLine(pBase, pTick, borderCol, 1.2f);

      if (farEnough(pTick, prevZLabel, 26.0f)) {
        if (std::abs(gz) < 1e-9) std::snprintf(buf, sizeof(buf), "0");
        else if (stepZ >= 1.0) std::snprintf(buf, sizeof(buf), "%.0f", gz);
        else if (stepZ >= 0.1) std::snprintf(buf, sizeof(buf), "%.1f", gz);
        else std::snprintf(buf, sizeof(buf), "%.2f", gz);
        drawList->AddText(ImVec2(pTick.x - 30.0f, pTick.y - 7.0f), tickTextCol, buf);
        prevZLabel = pTick;
      }
    }
    ImVec2 pZMax = project(frontX, backY, maxZ, center, scale);
    drawList->AddText(ImVec2(pZMax.x - 22.0f, pZMax.y - 18.0f), axisColZ, zLabel.empty() ? "+Z" : zLabel.c_str());
  }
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

    drawList->AddLine(b000, b100, boxCol, 1.2f);
    drawList->AddLine(b100, b110, boxCol, 1.2f);
    drawList->AddLine(b110, b010, boxCol, 1.2f);
    drawList->AddLine(b010, b000, boxCol, 1.2f);

    drawList->AddLine(b001, b101, boxCol, 1.2f);
    drawList->AddLine(b101, b111, boxCol, 1.2f);
    drawList->AddLine(b111, b011, boxCol, 1.2f);
    drawList->AddLine(b011, b001, boxCol, 1.2f);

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

void Plot3D::drawDesmosAxesAndGrid(ImDrawList* drawList, ImVec2 center, float scale,
                                   float minX, float maxX, float minY, float maxY, float minZ, float maxZ) {
  float maxXY = std::max({std::abs(minX), std::abs(maxX), std::abs(minY), std::abs(maxY), 3.0f});
  float axisLen = maxXY * 1.25f;
  float maxZAbs = std::max({std::abs(minZ), std::abs(maxZ), 3.0f}) * 1.25f;

  // 1. Soft Circular Ground Disc at Z = 0 (Desmos 3D Signature)
  if (showGrid) {
    ImU32 discBg = isDark_ ? IM_COL32(22, 25, 33, 70) : IM_COL32(235, 238, 245, 90);
    ImU32 ringCol = isDark_ ? IM_COL32(70, 80, 105, 55) : IM_COL32(170, 180, 200, 80);
    ImU32 gridLineCol = isDark_ ? IM_COL32(65, 75, 95, 45) : IM_COL32(180, 190, 205, 65);

    // Subtle background circle at Z = 0
    const int segs = 48;
    std::vector<ImVec2> discPts(segs);
    for (int i = 0; i < segs; ++i) {
      float theta = (float)i * 2.0f * 3.14159265f / segs;
      discPts[i] = project(axisLen * std::cos(theta), axisLen * std::sin(theta), 0.0f, center, scale);
    }
    drawList->AddConvexPolyFilled(discPts.data(), segs, discBg);

    // Concentric coordinate rings
    const int numRings = 4;
    for (int r = 1; r <= numRings; ++r) {
      float rad = axisLen * ((float)r / (float)numRings);
      for (int i = 0; i < segs; ++i) {
        float t0 = (float)i * 2.0f * 3.14159265f / segs;
        float t1 = (float)(i + 1) * 2.0f * 3.14159265f / segs;
        ImVec2 p0 = project(rad * std::cos(t0), rad * std::sin(t0), 0.0f, center, scale);
        ImVec2 p1 = project(rad * std::cos(t1), rad * std::sin(t1), 0.0f, center, scale);
        drawList->AddLine(p0, p1, ringCol, 1.0f);
      }
    }

    // Ground Plane orthogonal grid lines through origin
    int numGrid = (int)std::ceil(axisLen);
    if (numGrid > 8) numGrid = 8;
    float step = axisLen / std::max(1, numGrid);

    for (int i = -numGrid; i <= numGrid; ++i) {
      if (i == 0) continue; // Axes handle 0
      float g = (float)i * step;
      float chord = std::sqrt(std::max(0.0f, axisLen * axisLen - g * g));
      if (chord <= 0.1f) continue;

      // Lines parallel to Y
      ImVec2 py0 = project(g, -chord, 0.0f, center, scale);
      ImVec2 py1 = project(g, chord, 0.0f, center, scale);
      drawList->AddLine(py0, py1, gridLineCol, 1.0f);

      // Lines parallel to X
      ImVec2 px0 = project(-chord, g, 0.0f, center, scale);
      ImVec2 px1 = project(chord, g, 0.0f, center, scale);
      drawList->AddLine(px0, px1, gridLineCol, 1.0f);
    }
  }

  // 2. Desmos 3D Central Coordinate Axes (Red X, Green Y, Blue Z)
  ImVec2 orig = project(0.0f, 0.0f, 0.0f, center, scale);

  // X Axis (Red)
  ImVec2 xNeg = project(-axisLen, 0.0f, 0.0f, center, scale);
  ImVec2 xPos = project(axisLen, 0.0f, 0.0f, center, scale);
  drawList->AddLine(xNeg, orig, IM_COL32(235, 65, 65, 110), 1.5f);
  drawList->AddLine(orig, xPos, IM_COL32(235, 55, 55, 255), 2.5f);

  // X arrow & label
  drawList->AddCircleFilled(xPos, 3.5f, IM_COL32(235, 55, 55, 255));
  drawList->AddText(ImVec2(xPos.x + 5.0f, xPos.y - 7.0f), IM_COL32(245, 80, 80, 255), "+x");

  // Y Axis (Green)
  ImVec2 yNeg = project(0.0f, -axisLen, 0.0f, center, scale);
  ImVec2 yPos = project(0.0f, axisLen, 0.0f, center, scale);
  drawList->AddLine(yNeg, orig, IM_COL32(50, 205, 50, 110), 1.5f);
  drawList->AddLine(orig, yPos, IM_COL32(45, 200, 45, 255), 2.5f);

  // Y arrow & label
  drawList->AddCircleFilled(yPos, 3.5f, IM_COL32(45, 200, 45, 255));
  drawList->AddText(ImVec2(yPos.x + 5.0f, yPos.y - 7.0f), IM_COL32(65, 225, 65, 255), "+y");

  // Z Axis (Blue)
  ImVec2 zNeg = project(0.0f, 0.0f, -maxZAbs, center, scale);
  ImVec2 zPos = project(0.0f, 0.0f, maxZAbs, center, scale);
  drawList->AddLine(zNeg, orig, IM_COL32(45, 150, 245, 110), 1.5f);
  drawList->AddLine(orig, zPos, IM_COL32(40, 145, 245, 255), 2.5f);

  // Z arrow & label
  drawList->AddCircleFilled(zPos, 3.5f, IM_COL32(40, 145, 245, 255));
  drawList->AddText(ImVec2(zPos.x + 5.0f, zPos.y - 7.0f), IM_COL32(65, 165, 255, 255), "+z");

  // Origin point
  drawList->AddCircleFilled(orig, 3.0f, isDark_ ? IM_COL32(200, 205, 220, 200) : IM_COL32(50, 50, 60, 200));

  // 3. Desmos 3D Coordinate Numbers & Ticks along Axes
  int tickDivs = 3;
  float tickStepXY = std::round((axisLen * 0.70f) / tickDivs);
  if (tickStepXY < 1.0f) tickStepXY = 1.0f;

  ImU32 tickTextCol = isDark_ ? IM_COL32(210, 218, 230, 220) : IM_COL32(45, 50, 60, 220);

  // X Ticks
  for (int sign : {-1, 1}) {
    for (int t = 1; t <= tickDivs; ++t) {
      float v = sign * t * tickStepXY;
      if (std::abs(v) > axisLen * 0.90f) continue;
      ImVec2 p = project(v, 0.0f, 0.0f, center, scale);
      ImVec2 tA = project(v, -axisLen * 0.02f, 0.0f, center, scale);
      ImVec2 tB = project(v, axisLen * 0.02f, 0.0f, center, scale);
      drawList->AddLine(tA, tB, IM_COL32(235, 75, 75, 180), 1.2f);

      char buf[16];
      std::snprintf(buf, sizeof(buf), "%g", v);
      drawList->AddText(ImVec2(p.x + 2.0f, p.y + 2.0f), tickTextCol, buf);
    }
  }

  // Y Ticks
  for (int sign : {-1, 1}) {
    for (int t = 1; t <= tickDivs; ++t) {
      float v = sign * t * tickStepXY;
      if (std::abs(v) > axisLen * 0.90f) continue;
      ImVec2 p = project(0.0f, v, 0.0f, center, scale);
      ImVec2 tA = project(-axisLen * 0.02f, v, 0.0f, center, scale);
      ImVec2 tB = project(axisLen * 0.02f, v, 0.0f, center, scale);
      drawList->AddLine(tA, tB, IM_COL32(50, 205, 50, 180), 1.2f);

      char buf[16];
      std::snprintf(buf, sizeof(buf), "%g", v);
      drawList->AddText(ImVec2(p.x + 2.0f, p.y + 2.0f), tickTextCol, buf);
    }
  }

  // Z Ticks
  float tickStepZ = std::round((maxZAbs * 0.70f) / tickDivs);
  if (tickStepZ < 1.0f) tickStepZ = 1.0f;
  for (int sign : {-1, 1}) {
    for (int t = 1; t <= tickDivs; ++t) {
      float v = sign * t * tickStepZ;
      if (std::abs(v) > maxZAbs * 0.90f) continue;
      ImVec2 p = project(0.0f, 0.0f, v, center, scale);
      ImVec2 tA = project(-axisLen * 0.02f, 0.0f, v, center, scale);
      ImVec2 tB = project(axisLen * 0.02f, 0.0f, v, center, scale);
      drawList->AddLine(tA, tB, IM_COL32(45, 150, 245, 180), 1.2f);

      char buf[16];
      std::snprintf(buf, sizeof(buf), "%g", v);
      drawList->AddText(ImVec2(p.x + 3.0f, p.y - 6.0f), tickTextCol, buf);
    }
  }
}

void Plot3D::drawColorbar(ImDrawList* drawList, ImVec2 canvasPos, ImVec2 canvasSize, double minZ, double maxZ) {
  if (canvasSize.x < 240.0f || canvasSize.y < 160.0f) return;

  float barWidth = 16.0f;
  float barHeight = canvasSize.y * 0.55f;
  float x0 = canvasPos.x + canvasSize.x - barWidth - 55.0f;
  float y0 = canvasPos.y + (canvasSize.y - barHeight) * 0.5f;

  const int steps = 40;
  float stepH = barHeight / steps;

  for (int i = 0; i < steps; ++i) {
    double tTop = 1.0 - (double)i / steps;
    double tBot = 1.0 - (double)(i + 1) / steps;
    ImU32 cTop = getColorForHeight(tTop, 1.0f, false, 0.0f);
    ImU32 cBot = getColorForHeight(tBot, 1.0f, false, 0.0f);

    ImVec2 p0(x0, y0 + i * stepH);
    ImVec2 p1(x0 + barWidth, y0 + (i + 1) * stepH);
    drawList->AddRectFilledMultiColor(p0, p1, cTop, cTop, cBot, cBot);
  }

  // Border
  drawList->AddRect(ImVec2(x0, y0), ImVec2(x0 + barWidth, y0 + barHeight),
                    isDark_ ? IM_COL32(120, 130, 150, 255) : IM_COL32(60, 60, 60, 255), 1.0f);

  // Tick marks and numeric labels (5 ticks)
  ImU32 textCol = isDark_ ? IM_COL32(220, 225, 235, 255) : IM_COL32(30, 30, 30, 255);
  for (int i = 0; i <= 4; ++i) {
    float frac = (float)i / 4.0f;
    float y = y0 + (1.0f - frac) * barHeight;
    drawList->AddLine(ImVec2(x0 + barWidth, y), ImVec2(x0 + barWidth + 4.0f, y), textCol, 1.0f);

    double val = minZ + frac * (maxZ - minZ);
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1) << val;
    drawList->AddText(ImVec2(x0 + barWidth + 7.0f, y - 6.0f), textCol, ss.str().c_str());
  }
}

void Plot3D::drawOrientationTriad(ImDrawList* drawList, ImVec2 canvasPos, ImVec2 canvasSize) {
  if (canvasSize.x < 180.0f || canvasSize.y < 140.0f) return;

  ImVec2 triadCenter(canvasPos.x + 45.0f, canvasPos.y + canvasSize.y - 45.0f);
  float az = azimuth * DEG_TO_RAD;
  float el = elevation * DEG_TO_RAD;
  float cosAz = std::cos(az), sinAz = std::sin(az);
  float cosEl = std::cos(el), sinEl = std::sin(el);

  auto projectTriad = [&](float x, float y, float z) -> ImVec2 {
    float camX = -sinAz * x + cosAz * y;
    float camY = -cosAz * sinEl * x - sinAz * sinEl * y + cosEl * z;
    return ImVec2(triadCenter.x + camX * 28.0f, triadCenter.y - camY * 28.0f);
  };

  // Background circle for gizmo
  drawList->AddCircleFilled(triadCenter, 32.0f, isDark_ ? IM_COL32(20, 22, 28, 180) : IM_COL32(240, 242, 246, 180));
  drawList->AddCircle(triadCenter, 32.0f, isDark_ ? IM_COL32(60, 65, 80, 200) : IM_COL32(180, 185, 195, 200));

  ImVec2 pX = projectTriad(1.0f, 0.0f, 0.0f);
  ImVec2 pY = projectTriad(0.0f, 1.0f, 0.0f);
  ImVec2 pZ = projectTriad(0.0f, 0.0f, 1.0f);

  drawList->AddLine(triadCenter, pX, IM_COL32(235, 60, 60, 255), 2.2f);
  drawList->AddText(ImVec2(pX.x + 2.0f, pX.y - 6.0f), IM_COL32(235, 60, 60, 255), "X");

  drawList->AddLine(triadCenter, pY, IM_COL32(60, 210, 60, 255), 2.2f);
  drawList->AddText(ImVec2(pY.x + 2.0f, pY.y - 6.0f), IM_COL32(60, 210, 60, 255), "Y");

  drawList->AddLine(triadCenter, pZ, IM_COL32(60, 150, 245, 255), 2.2f);
  drawList->AddText(ImVec2(pZ.x + 2.0f, pZ.y - 6.0f), IM_COL32(60, 150, 245, 255), "Z");
}

void Plot3D::inspectNearestVertex(ImVec2 mousePos, ImVec2 center, float scale) {
  float bestDistSq = 25.0f * 25.0f;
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
    isTipPinned_ = true;
  } else {
    showDataTip_ = false;
    isTipPinned_ = false;
  }
}

void Plot3D::render(const char* title, bool* p_open) {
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

  ImGui::Begin(title, p_open, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

  if (!hasData()) {
    ImGui::TextDisabled("No 3D data loaded. Type 'surf(peaks)' or 'plot3(x, y, z)' in Command Window.");
    ImGui::End();
    return;
  }

  // Minimal Top Header Bar (leaves 92%+ of Figure 2 for the 3D viewport)
  if (toolbarButton(holdState ? "Hold: ON" : "Hold: OFF", true)) holdState = !holdState;

  wrapSameLine(104.0f);
  ImGui::SetNextItemWidth(100.0f);
  int currentCmap = static_cast<int>(colormap);
  const char* cmapNames[] = {"Parula", "Jet", "Viridis", "Hot", "Cool", "Plasma", "Turbo", "Desmos", "Sunset"};
  if (ImGui::Combo("##Colormap", &currentCmap, cmapNames, 9)) {
    colormap = static_cast<Colormap>(currentCmap);
  }

  if (toolbarButton(showTransformPanel_ ? "Hide Inspector" : "Inspector")) {
    showTransformPanel_ = !showTransformPanel_;
  }

  if (toolbarButton(showTransformPanel_ ? "Hide Light" : "Light & Vec")) {
    showTransformPanel_ = !showTransformPanel_;
  }

  if (recorder_.isRecording()) {
    wrapSameLine(120.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 60, 60, 255));
    if (recorder_.mode() == MediaRecorderState::Mode::TurntableRecording) {
      ImGui::Text("TURNTABLE %d/%d", recorder_.currentFrame(), recorder_.targetFrames());
    } else {
      ImGui::Text("REC %.1fs", recorder_.durationSeconds());
    }
    ImGui::PopStyleColor();
    if (toolbarButton("Stop & Save")) stopRecording();
  } else {
    if (toolbarButton("Export...")) ImGui::OpenPopup("Plot3DExportPopup");
    if (ImGui::BeginPopup("Plot3DExportPopup")) {
      if (ImGui::MenuItem("Save Image (plot3d.png)")) saveImage("plot3d.png");
      if (ImGui::MenuItem("360 Turntable Video (plot3d_turntable.mp4)")) startTurntableRecording("plot3d_turntable.mp4", 120, 30);
      if (ImGui::MenuItem("Record Live Video (plot3d_live.mp4)")) startLiveRecording("plot3d_live.mp4", 30);
      if (showDataTip_) {
        ImGui::Separator();
        if (ImGui::MenuItem("Clear Data Tip")) clearDataTip();
      }
      ImGui::EndPopup();
    }
  }

  if (toolbarButton(isUndocked_ ? "Dock" : "Undock")) {
    if (isUndocked_) dockToMain();
    else separateToWindow();
  }

  char azElBuf[48];
  std::snprintf(azElBuf, sizeof(azElBuf), "Az:%.0f El:%.0f %.1fx", azimuth, elevation, zoom);
  float azW = ImGui::CalcTextSize(azElBuf).x + 8.0f;
  float rightEdge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
  if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + azW <= rightEdge) {
    ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - azW + 4.0f);
    ImGui::TextDisabled("%s", azElBuf);
  }

  // Interactive Rotations & Vector Controls Panel with responsive flow
  if (showTransformPanel_) {
    ImGui::Separator();
    ImGui::SetNextItemWidth(85.0f);
    ImGui::SliderFloat("Rot X", &rotAngleX, -180.0f, 180.0f, "%.0f");
    wrapSameLine(130.0f);
    ImGui::SetNextItemWidth(85.0f);
    ImGui::SliderFloat("Rot Y", &rotAngleY, -180.0f, 180.0f, "%.0f");
    wrapSameLine(130.0f);
    ImGui::SetNextItemWidth(85.0f);
    ImGui::SliderFloat("Rot Z", &rotAngleZ, -180.0f, 180.0f, "%.0f");
    wrapSameLine(135.0f);
    ImGui::SetNextItemWidth(80.0f);
    ImGui::SliderFloat("Light Az", &lightAzimuth, -180.0f, 180.0f, "%.0f");
    wrapSameLine(135.0f);
    ImGui::SetNextItemWidth(80.0f);
    ImGui::SliderFloat("Light El", &lightElevation, 0.0f, 90.0f, "%.0f");
    if (toolbarButton("Add XYZ Basis")) {
      addVector("X-axis", 2.0f, 0.0f, 0.0f);
      addVector("Y-axis", 0.0f, 2.0f, 0.0f);
      addVector("Z-axis", 0.0f, 0.0f, 2.0f);
    }
    if (toolbarButton("Clear Vectors")) {
      clearVectors();
    }
  }

  ImGui::Separator();

  // Split viewport: 3D Canvas on left + optional collapsible Inspector on right
  float inspectorW = showTransformPanel_ ? 245.0f : 0.0f;
  ImVec2 totalAvail = ImGui::GetContentRegionAvail();
  ImVec2 canvasPos = ImGui::GetCursorScreenPos();
  ImVec2 canvasSize(std::max(80.0f, totalAvail.x - (showTransformPanel_ ? (inspectorW + 8.0f) : 0.0f)),
                    std::max(80.0f, totalAvail.y));

  ImDrawList* drawList = ImGui::GetWindowDrawList();

  // Adaptive Dark/Light canvas background
  ImU32 bgCol = isDark_ ? IM_COL32(18, 20, 24, 255) : IM_COL32(245, 246, 248, 255);
  ImU32 borderCol = isDark_ ? IM_COL32(48, 52, 62, 255) : IM_COL32(195, 200, 205, 255);

  drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgCol);
  drawList->AddRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), borderCol);

  // Push clip rect to ensure 3D projection never bleeds over toolbars or neighboring docked windows
  drawList->PushClipRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), true);

  ImGui::InvisibleButton("3d_canvas", canvasSize);
  bool isHovered = ImGui::IsItemHovered();
  ImVec2 mousePos = ImGui::GetMousePos();

  canvasScreenX_ = canvasPos.x;
  canvasScreenY_ = canvasPos.y;
  canvasWidth_ = canvasSize.x;
  canvasHeight_ = canvasSize.y;

  // Center and Scale computation
  ImVec2 center(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
  float scale = std::min(canvasSize.x, canvasSize.y) * 0.12f * zoom;

  // Turntable animation step
  if (recorder_.mode() == MediaRecorderState::Mode::TurntableRecording) {
    azimuth += 360.0f / static_cast<float>(recorder_.targetFrames());
    while (azimuth > 180.0f) azimuth -= 360.0f;
    while (azimuth < -180.0f) azimuth += 360.0f;
  }

  // Mouse Interaction: Smooth cursor-anchored zoom via wheel & hotkeys
  if (isHovered) {
    float wheel = ImGui::GetIO().MouseWheel;
    if (wheel != 0.0f) {
      float factor = (wheel > 0.0f ? 1.15f : 0.87f);
      float oldZoom = zoom;
      zoom = std::clamp(zoom * factor, 0.10f, 50.0f);
      float actualFactor = zoom / oldZoom;
      pan.x = (mousePos.x - center.x) - actualFactor * (mousePos.x - center.x - pan.x);
      pan.y = (mousePos.y - center.y) - actualFactor * (mousePos.y - center.y - pan.y);
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Equal) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd)) zoomIn(1.25f);
    if (ImGui::IsKeyPressed(ImGuiKey_Minus) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract)) zoomOut(1.25f);
    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) resetView();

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
        // Drag = Orbit Camera (model turns in direction of mouse drag)
        azimuth -= delta.x * 0.40f;
        elevation -= delta.y * 0.40f;
        elevation = std::clamp(elevation, -89.0f, 89.0f);
        while (azimuth > 180.0f) azimuth -= 360.0f;
        while (azimuth < -180.0f) azimuth += 360.0f;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
      }
      lastMousePos_ = mousePos;
    } else {
      isDragging_ = false;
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

  // Compute comprehensive geometry bounding box (surface, curves, and vectors)
  float dataMinX = 1e9f, dataMaxX = -1e9f;
  float dataMinY = 1e9f, dataMaxY = -1e9f;
  float dataMinZ = 1e9f, dataMaxZ = -1e9f;
  bool hasBounds = false;

  if (surface_.rows > 1 && surface_.cols > 1 && !surface_.X.empty()) {
    dataMinX = std::min(dataMinX, (float)*std::min_element(surface_.X.begin(), surface_.X.end()));
    dataMaxX = std::max(dataMaxX, (float)*std::max_element(surface_.X.begin(), surface_.X.end()));
    dataMinY = std::min(dataMinY, (float)*std::min_element(surface_.Y.begin(), surface_.Y.end()));
    dataMaxY = std::max(dataMaxY, (float)*std::max_element(surface_.Y.begin(), surface_.Y.end()));
    dataMinZ = std::min(dataMinZ, (float)surface_.minZ);
    dataMaxZ = std::max(dataMaxZ, (float)surface_.maxZ);
    hasBounds = true;
  }

  for (const auto& c : curves_) {
    for (size_t i = 0; i < c.x.size(); ++i) {
      dataMinX = std::min(dataMinX, (float)c.x[i]);
      dataMaxX = std::max(dataMaxX, (float)c.x[i]);
      dataMinY = std::min(dataMinY, (float)c.y[i]);
      dataMaxY = std::max(dataMaxY, (float)c.y[i]);
      dataMinZ = std::min(dataMinZ, (float)c.z[i]);
      dataMaxZ = std::max(dataMaxZ, (float)c.z[i]);
      hasBounds = true;
    }
  }

  for (const auto& v : vectors_) {
    dataMinX = std::min({dataMinX, v.ox, v.ox + v.u});
    dataMaxX = std::max({dataMaxX, v.ox, v.ox + v.u});
    dataMinY = std::min({dataMinY, v.oy, v.oy + v.v});
    dataMaxY = std::max({dataMaxY, v.oy, v.oy + v.v});
    dataMinZ = std::min({dataMinZ, v.oz, v.oz + v.w});
    dataMaxZ = std::max({dataMaxZ, v.oz, v.oz + v.w});
    hasBounds = true;
  }

  if (!hasBounds) {
    dataMinX = -3.0f; dataMaxX = 3.0f;
    dataMinY = -3.0f; dataMaxY = 3.0f;
    dataMinZ = -3.0f; dataMaxZ = 3.0f;
  }

  // Ensure all 3 backdrop planes are PERFECT SQUARES and of the EXACT SAME SIZE
  float minX, maxX, minY, maxY, minZ, maxZ;
  bool spansOrigin = (dataMinX <= 0.0f && dataMaxX >= 0.0f) ||
                     (dataMinY <= 0.0f && dataMaxY >= 0.0f) ||
                     (dataMinZ <= 0.0f && dataMaxZ >= 0.0f);

  if (spansOrigin) {
    float maxAbs = std::max({
      std::abs(dataMinX), std::abs(dataMaxX),
      std::abs(dataMinY), std::abs(dataMaxY),
      std::abs(dataMinZ), std::abs(dataMaxZ),
      3.0f
    });
    // Add 10% padding so data is cleanly bounded inside the planes
    float L = std::ceil(maxAbs * 1.10f);
    minX = -L; maxX = L;
    minY = -L; maxY = L;
    minZ = -L; maxZ = L;
  } else {
    float spanX = dataMaxX - dataMinX;
    float spanY = dataMaxY - dataMinY;
    float spanZ = dataMaxZ - dataMinZ;
    float maxSpan = std::max({spanX, spanY, spanZ, 3.0f});
    float halfL = maxSpan * 0.55f;
    float midX = (dataMinX + dataMaxX) * 0.5f;
    float midY = (dataMinY + dataMaxY) * 0.5f;
    float midZ = (dataMinZ + dataMaxZ) * 0.5f;
    minX = midX - halfL; maxX = midX + halfL;
    minY = midY - halfL; maxY = midY + halfL;
    minZ = midZ - halfL; maxZ = midZ + halfL;
  }

  // 1. Draw 3D Dynamic Backdrop Planes (or Desmos / Box styles if selected)
  if (showBackdropPlanes) {
    drawBackdropPlanes(drawList, center, scale, minX, maxX, minY, maxY, minZ, maxZ);
  } else if (desmosStyleAxes) {
    drawDesmosAxesAndGrid(drawList, center, scale, minX, maxX, minY, maxY, minZ, maxZ);
  } else if (showGrid || showBox) {
    drawGridAndBox(drawList, center, scale, minX, maxX, minY, maxY, minZ, maxZ);
  }

  // 2. Draw Surface with Dynamic Directional Lighting (Phong / Lambert Shading & Specular Gloss)
  if (surface_.rows > 1 && surface_.cols > 1) {
    double zSpan = (surface_.maxZ - surface_.minZ);
    if (zSpan <= 0.0) zSpan = 1.0;

    size_t R = surface_.rows;
    size_t C = surface_.cols;

    float az = azimuth * DEG_TO_RAD;
    float el = elevation * DEG_TO_RAD;

    // Reuse quads cache across frames to eliminate heap allocations
    quadsCache_.clear();
    quadsCache_.reserve((R - 1) * (C - 1));

    // Exact Camera Eye Unit Vector matching project()
    float vx = std::cos(az) * std::cos(el);
    float vy = std::sin(az) * std::cos(el);
    float vz = std::sin(el);

    // Directional light from configurable azimuth and elevation
    float laz = lightAzimuth * DEG_TO_RAD;
    float lel = lightElevation * DEG_TO_RAD;
    float lx = std::cos(laz) * std::cos(lel);
    float ly = std::sin(laz) * std::cos(lel);
    float lz = std::sin(lel);

    // Blinn-Phong halfway vector for specular gloss
    float hx = lx + vx, hy = ly + vy, hz = lz + vz;
    float hLen = std::sqrt(hx * hx + hy * hy + hz * hz);
    if (hLen > 1e-6f) { hx /= hLen; hy /= hLen; hz /= hLen; }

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
        float tx, ty, tz;
        transformWorldPoint(avgX, avgY, avgZ, tx, ty, tz);
        float depth = tx * vx + ty * vy + tz * vz;

        // Surface normal in world space (accounting for zScale & local object rotations)
        float wx0, wy0, wz0, wx1, wy1, wz1, wx3, wy3, wz3;
        transformWorldPoint(x0, y0, z0, wx0, wy0, wz0);
        transformWorldPoint(x1, y1, z1, wx1, wy1, wz1);
        transformWorldPoint(x3, y3, z3, wx3, wy3, wz3);
        float dx1 = wx1 - wx0, dy1 = wy1 - wy0, dz1 = wz1 - wz0;
        float dx2 = wx3 - wx0, dy2 = wy3 - wy0, dz2 = wz3 - wz0;
        float nx = dy1 * dz2 - dz1 * dy2;
        float ny = dz1 * dx2 - dx1 * dz2;
        float nz = dx1 * dy2 - dy1 * dx2;
        float nLen = std::sqrt(nx * nx + ny * ny + nz * nz);

        bool isBackface = false;
        float lightingFactor = 1.0f;
        float spec = 0.0f;

        if (nLen > 1e-6f) {
          nx /= nLen; ny /= nLen; nz /= nLen;
          float viewDot = nx * vx + ny * vy + nz * vz;
          isBackface = (viewDot < 0.0f);
          float normalSign = isBackface ? -1.0f : 1.0f;

          if (enableLighting) {
            float diffuse = std::max(0.12f, normalSign * (nx * lx + ny * ly + nz * lz));
            lightingFactor = 0.32f + 0.68f * diffuse;

            if (specularGloss && !isBackface && hLen > 1e-6f) {
              float ndoth = std::max(0.0f, nx * hx + ny * hy + nz * hz);
              spec = std::pow(ndoth, 18.0f) * 0.40f;
            }
          }
        }

        double avgNormZ = ((surface_.Z[i00] + surface_.Z[i01] + surface_.Z[i11] + surface_.Z[i10]) * 0.25 - surface_.minZ) / zSpan;

        Quad3D q;
        q.p0 = project(x0, y0, z0, center, scale);
        q.p1 = project(x1, y1, z1, center, scale);
        q.p2 = project(x2, y2, z2, center, scale);
        q.p3 = project(x3, y3, z3, center, scale);
        q.depth = depth;
        q.isBackface = isBackface;
        q.color = getColorForHeight(avgNormZ, lightingFactor, isBackface, spec);
        quadsCache_.push_back(q);
      }
    }

    std::sort(quadsCache_.begin(), quadsCache_.end(), [](const Quad3D& a, const Quad3D& b) {
      return a.depth < b.depth;
    });

    ImU32 meshLineCol = isDark_ ? IM_COL32(20, 24, 32, 85) : IM_COL32(40, 45, 55, 85);

    for (const auto& q : quadsCache_) {
      if (mode == Plot3DMode::ShadedFaceted || (mode == Plot3DMode::ShadedSmooth && showMeshOverlay)) {
        drawList->AddQuadFilled(q.p0, q.p1, q.p2, q.p3, q.color);
        drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, meshLineCol, 0.75f);
      } else if (mode == Plot3DMode::ShadedSmooth) {
        drawList->AddQuadFilled(q.p0, q.p1, q.p2, q.p3, q.color);
        drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, q.color, 0.6f); // Seal sub-pixel hairline gaps
      } else if (mode == Plot3DMode::Wireframe) {
        drawList->AddQuad(q.p0, q.p1, q.p2, q.p3, q.color, lineWidth);
      } else if (mode == Plot3DMode::Points) {
        drawList->AddCircleFilled(q.p0, 2.5f, q.color);
      }
    }
  }

  // 3. Draw 3D Trajectory Curves (plot3) with smooth anti-aliased polylines & endpoints
  for (const auto& curve : curves_) {
    if (curve.x.size() < 2) continue;
    ImU32 col = ImGui::ColorConvertFloat4ToU32(curve.color);
    std::vector<ImVec2> pts;
    pts.reserve(curve.x.size());
    for (size_t i = 0; i < curve.x.size(); ++i) {
      pts.push_back(project((float)curve.x[i], (float)curve.y[i], (float)curve.z[i], center, scale));
    }
    drawList->AddPolyline(pts.data(), static_cast<int>(pts.size()), col, ImDrawFlags_None, curve.thickness);
    if (pts.size() <= 4) {
      drawList->AddCircleFilled(pts.back(), curve.thickness + 1.5f, col);
    }
  }

  // 4. Draw 3D Vectors with Arrowheads
  for (const auto& vec : vectors_) {
    ImU32 col = ImGui::ColorConvertFloat4ToU32(vec.color);
    ImVec2 originPt = project(vec.ox, vec.oy, vec.oz, center, scale);
    ImVec2 tipPt = project(vec.ox + vec.u, vec.oy + vec.v, vec.oz + vec.w, center, scale);

    drawList->AddLine(originPt, tipPt, col, 3.0f);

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

    drawList->AddText(ImVec2(tipPt.x + 6.0f, tipPt.y - 6.0f), col, vec.name.c_str());
  }

  // 5. Draw Orientation Triad (Compass Gizmo in bottom-left corner)
  if (showTriad) {
    drawOrientationTriad(drawList, canvasPos, canvasSize);
  }

  // 6. Draw Vertical Colorbar on the right
  if (showColorbar && surface_.rows > 1) {
    drawColorbar(drawList, canvasPos, canvasSize, surface_.minZ, surface_.maxZ);
  }

  // 6b. Draw 3D Figure Title at top center if present
  const std::string& activeTitle = !plotTitle.empty() ? plotTitle : surface_.title;
  if (!activeTitle.empty() && activeTitle != "3D Visualization") {
    ImVec2 tSz = ImGui::CalcTextSize(activeTitle.c_str());
    float tx = canvasPos.x + (canvasSize.x - tSz.x) * 0.5f;
    float ty = canvasPos.y + 8.0f;
    ImU32 pillBg = isDark_ ? IM_COL32(24, 27, 34, 200) : IM_COL32(255, 255, 255, 210);
    ImU32 pillTxt = isDark_ ? IM_COL32(230, 235, 245, 255) : IM_COL32(20, 25, 35, 255);
    drawList->AddRectFilled(ImVec2(tx - 8.0f, ty - 3.0f), ImVec2(tx + tSz.x + 8.0f, ty + tSz.y + 3.0f), pillBg, 4.0f);
    drawList->AddText(ImVec2(tx, ty), pillTxt, activeTitle.c_str());
  }

  // 7. Data Tip in 3D (clamped inside canvas)
  if (showDataTip_) {
    tipScreenPos_ = project(tipX_, tipY_, tipZ_, center, scale);
    drawList->AddCircleFilled(tipScreenPos_, 5.0f, IM_COL32(230, 40, 40, 255));
    drawList->AddCircle(tipScreenPos_, 7.0f, IM_COL32(255, 255, 255, 255), 0, 2.0f);

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3)
       << "X: " << tipX_ << "\nY: " << tipY_ << "\nZ: " << tipZ_;
    std::string tipText = ss.str();

    ImVec2 boxSize(88.0f, 52.0f);
    float bx = std::clamp(tipScreenPos_.x + 12.0f, canvasPos.x + 4.0f, canvasPos.x + canvasSize.x - boxSize.x - 4.0f);
    float by = std::clamp(tipScreenPos_.y - 35.0f, canvasPos.y + 4.0f, canvasPos.y + canvasSize.y - boxSize.y - 4.0f);
    ImVec2 boxPos(bx, by);

    ImU32 tipBg = isDark_ ? IM_COL32(32, 34, 42, 230) : IM_COL32(255, 255, 220, 240);
    ImU32 tipBorder = isDark_ ? IM_COL32(70, 75, 90, 220) : IM_COL32(100, 100, 100, 200);
    ImU32 tipTextCol = isDark_ ? IM_COL32(230, 235, 245, 255) : IM_COL32(20, 20, 20, 255);

    drawList->AddRectFilled(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y), tipBg, 4.0f);
    drawList->AddRect(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y), tipBorder, 4.0f);
    drawList->AddText(ImVec2(boxPos.x + 6.0f, boxPos.y + 4.0f), tipTextCol, tipText.c_str());
  }

  // 8. Capture Frame for Video Recording
  if (recorder_.isRecording()) {
    ImGuiIO& io = ImGui::GetIO();
    recorder_.captureFrame(canvasScreenX_, canvasScreenY_, canvasWidth_, canvasHeight_,
                           static_cast<int>(io.DisplaySize.y), io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
    if (!recorder_.isRecording()) {
      showNotification(recorder_.statusMessage());
    }
  }

  // 9. Floating Status Notification Toast
  if (!statusToast_.empty()) {
    auto now = std::chrono::steady_clock::now();
    auto elapsedSec = std::chrono::duration_cast<std::chrono::seconds>(now - toastTime_).count();
    if (elapsedSec < 5) {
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

  // 10. Floating Translucent View Preset Pill (Top-Left) & Telemetry Pill (Bottom-Right)
  ImVec2 savedCursor = ImGui::GetCursorScreenPos();
  ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + 10.0f, canvasPos.y + 10.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 3.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));
  if (ImGui::SmallButton("Iso")) setViewIsometric();
  ImGui::SameLine();
  if (ImGui::SmallButton("XY")) setViewTop();
  ImGui::SameLine();
  if (ImGui::SmallButton("XZ")) setViewFront();
  ImGui::SameLine();
  if (ImGui::SmallButton("YZ")) setViewSide();
  ImGui::SameLine();
  if (ImGui::SmallButton("Reset")) resetView();
  ImGui::PopStyleVar(2);
  ImGui::SetCursorScreenPos(savedCursor);

  char hudBuf[96];
  std::snprintf(hudBuf, sizeof(hudBuf), "Az: %.0f  El: %.0f  %.2fx  |  LMB: Orbit  RMB/Shift: Pan  Wheel: Zoom", azimuth, elevation, zoom);
  ImVec2 hudSz = ImGui::CalcTextSize(hudBuf);
  if (canvasSize.x > hudSz.x + 100.0f) {
    ImVec2 hp(canvasPos.x + canvasSize.x - hudSz.x - 14.0f, canvasPos.y + canvasSize.y - hudSz.y - 10.0f);
    ImU32 hudBg = isDark_ ? IM_COL32(20, 23, 30, 195) : IM_COL32(248, 250, 252, 210);
    ImU32 hudTxt = isDark_ ? IM_COL32(180, 190, 205, 235) : IM_COL32(50, 60, 75, 235);
    drawList->AddRectFilled(ImVec2(hp.x - 7.0f, hp.y - 3.0f), ImVec2(hp.x + hudSz.x + 7.0f, hp.y + hudSz.y + 3.0f), hudBg, 4.0f);
    drawList->AddText(hp, hudTxt, hudBuf);
  }

  drawList->PopClipRect();

  // Collapsible Right-Side 3D Studio Inspector Panel
  if (showTransformPanel_) {
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + canvasSize.x + 8.0f, canvasPos.y));
    if (ImGui::BeginChild("Plot3DInspector", ImVec2(inspectorW, canvasSize.y), ImGuiChildFlags_Borders)) {
      ImGui::TextDisabled("RENDERING");
      int currentMode = static_cast<int>(mode);
      const char* modeNames[] = {"Faceted", "Smooth", "Wireframe", "Points"};
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::Combo("##InspMode", &currentMode, modeNames, 4)) mode = static_cast<Plot3DMode>(currentMode);
      ImGui::Checkbox("3 Backdrop Planes", &showBackdropPlanes);
      ImGui::Checkbox("Acrylic Plane Fill", &showPlaneFills);
      ImGui::Checkbox("Plane Numbers", &showPlaneNumbers);
      ImGui::Checkbox("Grid Lines", &showGrid);
      ImGui::Checkbox("Bounding Box", &showBox);
      ImGui::Checkbox("Specular Gloss", &specularGloss);
      ImGui::Checkbox("Dual-Tone", &dualToneShading);
      ImGui::Checkbox("Triad", &showTriad);
      ImGui::Checkbox("Colorbar", &showColorbar);

      ImGui::Separator();
      ImGui::TextDisabled("CAMERA & SCALE");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##Opacity", &surfaceAlpha, 0.3f, 1.0f, "Opacity %.2f");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##ZScale", &zScale, 0.2f, 3.0f, "Z-Scale %.1fx");

      ImGui::Separator();
      ImGui::TextDisabled("ROTATION & LIGHT");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##RotX", &rotAngleX, -180.0f, 180.0f, "Rot X %.0f");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##RotY", &rotAngleY, -180.0f, 180.0f, "Rot Y %.0f");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##RotZ", &rotAngleZ, -180.0f, 180.0f, "Rot Z %.0f");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##LightAz", &lightAzimuth, -180.0f, 180.0f, "Light Az %.0f");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::SliderFloat("##LightEl", &lightElevation, 0.0f, 90.0f, "Light El %.0f");

      ImGui::Separator();
      ImGui::TextDisabled("3D VECTORS");
      if (ImGui::SmallButton("Add XYZ Basis")) {
        addVector("X-axis", 2.0f, 0.0f, 0.0f);
        addVector("Y-axis", 0.0f, 2.0f, 0.0f);
        addVector("Z-axis", 0.0f, 0.0f, 2.0f);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Clear")) clearVectors();
    }
    ImGui::EndChild();
  }
  ImGui::End();
}

} // namespace openmat::ide
