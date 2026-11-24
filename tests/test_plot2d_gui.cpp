#include <gtest/gtest.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "implot.h"
#include "plot2d.hpp"
#include "editor.hpp"

TEST(OpenMatPlot2D, RenderLifecycleNoAsserts) {
  ASSERT_TRUE(glfwInit());
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window = glfwCreateWindow(800, 600, "HeadlessPlot2DTest", nullptr, nullptr);
  ASSERT_NE(window, nullptr);
  glfwMakeContextCurrent(window);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImPlot::CreateContext();

  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");

  openmat::ide::Plot2D plot;
  plot.plotTitle = "Test Wave";
  plot.xLabel = "t (s)";
  plot.yLabel = "y(t)";
  plot.equalAspect = true;
  plot.showOriginAxes = true;
  std::vector<double> x = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
  std::vector<double> y1 = {0.0, 0.84, 0.90, 0.14, -0.75, -0.95};
  std::vector<double> y2 = {1.0, 0.54, -0.41, -0.98, -0.65, 0.28};

  plot.addSeries("sin(x)", x, y1);
  plot.addSeries("cos(x)", x, y2);

  bool open = true;
  for (int frame = 0; frame < 20; ++frame) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    if (frame == 3) {
      plot.zoomBy(1.25);
    } else if (frame == 6) {
      plot.zoomX(0.80);
    } else if (frame == 9) {
      plot.zoomY(1.50);
    } else if (frame == 12) {
      plot.zoomAt(2.5, 0.0, 1.30, 1.30);
    } else if (frame == 15) {
      plot.zoomAt(3.0, 0.5, 1.25, 1.0);
    } else if (frame == 17) {
      plot.resetView();
    }

    plot.render("Figure 1 (2D Plot)", &open);

    ImGuiContext& g = *ImGui::GetCurrentContext();
    EXPECT_EQ(g.ErrorCountCurrentFrame, 0) << "Dear ImGui reported recoverable error!";

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  }

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImPlot::DestroyContext();
  ImGui::DestroyContext();
  glfwDestroyWindow(window);
  glfwTerminate();
}

TEST(OpenMatPlot2D, MouseWheelZoomAtCursorMath) {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImPlot::CreateContext();

  openmat::ide::Plot2D plot;
  std::vector<double> x = {0.0, 10.0};
  std::vector<double> y = {0.0, 10.0};
  plot.addSeries("line", x, y);

  // Zoom centered at mouse cursor (3.0, 4.0) with factor 2.0
  plot.zoomAt(3.0, 4.0, 2.0, 2.0);
  EXPECT_TRUE(plot.hasTargetLimits());

  auto lim = plot.targetLimits();
  double originalSpanX = 11.0;
  double origTx = (3.0 - (-0.5)) / originalSpanX;
  double newSpanX = lim.X.Max - lim.X.Min;
  double newTx = (3.0 - lim.X.Min) / newSpanX;
  EXPECT_NEAR(origTx, newTx, 1e-6);

  double originalSpanY = 11.6;
  double origTy = (4.0 - (-0.8)) / originalSpanY;
  double newSpanY = lim.Y.Max - lim.Y.Min;
  double newTy = (4.0 - lim.Y.Min) / newSpanY;
  EXPECT_NEAR(origTy, newTy, 1e-6);

  ImPlot::DestroyContext();
  ImGui::DestroyContext();
}

TEST(OpenMatEditor, EmptyByDefaultAndLoadLifecycle) {
  openmat::ide::CodeEditor editor;

  // Requirement: Do not keep an unsaved file open in the window by default
  EXPECT_FALSE(editor.hasFileOpen());
  EXPECT_TRUE(editor.getText().empty());
  EXPECT_TRUE(editor.getFilePath().empty());

  // User explicitly clicks "New Script" (Ctrl+N)
  editor.newFile("test_script.m");
  EXPECT_TRUE(editor.hasFileOpen());
  EXPECT_EQ(editor.getFilePath(), "test_script.m");

  // User writes code and saves to file
  editor.setText("x = 1:10;\ny = sin(x);\nplot(x, y);\n");
  const std::string tmpPath = "temp_test_load.m";
  ASSERT_TRUE(editor.saveToFile(tmpPath));

  // User closes file (Ctrl+W)
  editor.clear();
  EXPECT_FALSE(editor.hasFileOpen());
  EXPECT_TRUE(editor.getText().empty());
  EXPECT_TRUE(editor.getFilePath().empty());

  // User clicks file in file explorer / Current Folder -> file loads into editor
  ASSERT_TRUE(editor.loadFromFile(tmpPath));
  EXPECT_TRUE(editor.hasFileOpen());
  EXPECT_EQ(editor.getFilePath(), tmpPath);
  EXPECT_NE(editor.getText().find("sin(x)"), std::string::npos);

  // Clean up disk
  std::remove(tmpPath.c_str());
}

TEST(OpenMatEditor, UndoRedoAndModificationState) {
  openmat::ide::CodeEditor editor;
  const std::string tmpPath = "temp_undo_redo_test.m";

  editor.newFile(tmpPath);
  EXPECT_TRUE(editor.hasFileOpen());
  EXPECT_FALSE(editor.isModified());

  // Set initial text and save
  editor.setText("a = 1;\n");
  EXPECT_TRUE(editor.saveToFile(tmpPath, true));
  EXPECT_FALSE(editor.isModified());

  // When unmodified, saveToFile() recognizes no changes needed
  EXPECT_TRUE(editor.saveToFile("", false));
  EXPECT_FALSE(editor.isModified());

  // Verify Undo / Redo lifecycle
  EXPECT_FALSE(editor.canUndo());
  EXPECT_FALSE(editor.canRedo());

  std::remove(tmpPath.c_str());
}
