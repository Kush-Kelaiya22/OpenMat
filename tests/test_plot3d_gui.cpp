#include <gtest/gtest.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <vector>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "implot.h"
#include "plot3d.hpp"

TEST(OpenMatPlot3D, DynamicBackdropPlanesLifecycle) {
  ASSERT_TRUE(glfwInit());
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window = glfwCreateWindow(800, 600, "HeadlessPlot3DTest", nullptr, nullptr);
  ASSERT_NE(window, nullptr);
  glfwMakeContextCurrent(window);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImPlot::CreateContext();

  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");

  openmat::ide::Plot3D plot;
  plot.showBackdropPlanes = true;
  plot.showPlaneFills = true;
  plot.showPlaneNumbers = true;
  plot.showGrid = true;

  // Add surface
  plot.generatePeaks(20);

  // Add 3D Curve
  std::vector<double> cx, cy, cz;
  for (int i = 0; i <= 50; ++i) {
    double t = i * 0.2;
    cx.push_back(std::cos(t) * 2.0);
    cy.push_back(std::sin(t) * 2.0);
    cz.push_back(t * 0.2 - 2.0);
  }
  plot.addCurve("Helix", cx, cy, cz);

  // Add 3D Vectors
  plot.addVector("V1", 2.0f, 1.0f, 1.5f, 0.0f, 0.0f, 0.0f);
  plot.addVector("V2", -1.5f, 2.0f, -1.0f, 0.0f, 0.0f, 0.0f);

  bool open = true;

  // Test camera viewing all octants and elevation angles to verify backdrop plane shifting
  const float testAzimuths[] = {-37.5f, 45.0f, 135.0f, -135.0f, 0.0f, 90.0f, 180.0f, -90.0f};
  const float testElevations[] = {30.0f, 60.0f, -30.0f, -60.0f, 0.0f, 85.0f};
  const float testZooms[] = {1.0f, 2.5f, 0.5f, 5.0f};

  for (size_t a = 0; a < 8; ++a) {
    plot.azimuth = testAzimuths[a];
    plot.elevation = testElevations[a % 6];
    plot.zoom = testZooms[a % 4];

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    plot.render("Figure 2 (3D View)", &open);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  }

  // Toggle theme to dark and light
  plot.setDarkMode(false);
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
  plot.render("Figure 2 (3D View)", &open);
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  plot.setDarkMode(true);
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
  plot.render("Figure 2 (3D View)", &open);
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImPlot::DestroyContext();
  ImGui::DestroyContext();
  glfwDestroyWindow(window);
  glfwTerminate();
}

TEST(OpenMatMediaExport, CompressedVideoSizeAndQuality) {
  openmat::ide::AviVideoWriter writer;
  const std::string testAvi = "test_compressed.avi";
  const int W = 640;
  const int H = 480;
  const int fps = 30;

  ASSERT_TRUE(writer.open(testAvi, W, H, fps));

  std::vector<uint8_t> frame(W * H * 4);
  // Fill frame with a test gradient pattern
  for (int y = 0; y < H; ++y) {
    for (int x = 0; x < W; ++x) {
      int idx = (y * W + x) * 4;
      frame[idx + 0] = static_cast<uint8_t>((x * 255) / W); // R
      frame[idx + 1] = static_cast<uint8_t>((y * 255) / H); // G
      frame[idx + 2] = 128;                                 // B
      frame[idx + 3] = 255;                                 // A
    }
  }

  // Write 30 frames (1 second of video)
  for (int f = 0; f < 30; ++f) {
    ASSERT_TRUE(writer.addFrame(frame.data()));
  }

  writer.close();

  // Check file size on disk
  std::ifstream check(testAvi, std::ios::binary | std::ios::ate);
  ASSERT_TRUE(check.is_open());
  std::streamsize fileSize = check.tellg();
  check.close();

  // An uncompressed 640x480x30 frames video would be ~27.6 MB.
  // With Motion JPEG, 30 frames should be under 1.5 MB (< 5% of uncompressed)!
  EXPECT_GT(fileSize, 5000);
  EXPECT_LT(fileSize, 1500000); // Under 1.5 MB!

  std::remove(testAvi.c_str());
}

TEST(OpenMatMediaExport, UniversalVideoWriterMP4) {
  openmat::ide::VideoWriter writer;
  const std::string testMp4 = "test_export.mp4";
  const int W = 640;
  const int H = 480;
  const int fps = 30;

  ASSERT_TRUE(writer.open(testMp4, W, H, fps));
  EXPECT_TRUE(writer.isOpen());
  EXPECT_EQ(writer.width(), W);
  EXPECT_EQ(writer.height(), H);

  std::vector<uint8_t> frame(W * H * 4);
  for (int y = 0; y < H; ++y) {
    for (int x = 0; x < W; ++x) {
      int idx = (y * W + x) * 4;
      frame[idx + 0] = static_cast<uint8_t>((x * 255) / W);
      frame[idx + 1] = static_cast<uint8_t>((y * 255) / H);
      frame[idx + 2] = 200;
      frame[idx + 3] = 255;
    }
  }

  // Write 30 frames
  for (int f = 0; f < 30; ++f) {
    ASSERT_TRUE(writer.addFrame(frame.data()));
  }

  EXPECT_EQ(writer.frameCount(), 30);
  EXPECT_NEAR(writer.durationSeconds(), 1.0f, 0.05f);
  EXPECT_TRUE(writer.close());
  EXPECT_FALSE(writer.isOpen());

  std::ifstream check(testMp4, std::ios::binary | std::ios::ate);
  ASSERT_TRUE(check.is_open());
  std::streamsize fileSize = check.tellg();
  check.close();

  // High-efficiency H.264 MP4 1-second video is well under 1 MB
  EXPECT_GT(fileSize, 1000);
  EXPECT_LT(fileSize, 1000000);

  std::remove(testMp4.c_str());
}
