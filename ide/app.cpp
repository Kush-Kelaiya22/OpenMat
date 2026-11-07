#include "app.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "imgui.h"
#include "imgui_internal.h"
#include "implot.h"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"

namespace openmat::ide {

App::App() {
  log_.push_back({"OpenMat " + std::string(version()) + " Desktop IDE\n", false});
  log_.push_back({backend::getDeviceDescription() + "\n", false});
  log_.push_back({"Type commands in the 'Command Window' below or press 'Run (F5)' in the Editor.\n\n", false});
}

void App::init() {
  // Pre-seed demo plot series: sin(x) and cos(x)
  PlotSeries s1;
  s1.name = "sin(x)";
  s1.x.resize(200);
  s1.y.resize(200);
  for (size_t i = 0; i < 200; ++i) {
    s1.x[i] = i * 0.06283;
    s1.y[i] = std::sin(s1.x[i]);
  }
  activePlots_.push_back(s1);

  PlotSeries s2;
  s2.name = "cos(x)*0.8";
  s2.x.resize(200);
  s2.y.resize(200);
  for (size_t i = 0; i < 200; ++i) {
    s2.x[i] = i * 0.06283;
    s2.y[i] = std::cos(s2.x[i]) * 0.8;
  }
  activePlots_.push_back(s2);
}

void App::drawFrame() {
  drawDockspace();
  drawCurrentFolder();
  drawEditor();
  drawCommandWindow();
  drawWorkspace();
  drawHistory();
  drawFigures();
}

void App::drawDockspace() {
  ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  ImGui::SetNextWindowViewport(viewport->ID);

  ImGuiWindowFlags host_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                ImGuiWindowFlags_MenuBar;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

  ImGui::Begin("OpenMatDockSpaceHost", nullptr, host_flags);
  ImGui::PopStyleVar(3);

  drawToolstrip();

  ImGuiID dockspace_id = ImGui::GetID("OpenMatDockSpace");
  ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

  // Set up standard MATLAB desktop layout on first run
  if (firstLayout_) {
    firstLayout_ = false;
    ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockspace_id);
    if (!node || !node->IsSplitNode()) {
      ImGui::DockBuilderRemoveNode(dockspace_id);
      ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
      ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

      ImGuiID left, mid, right, midTop, midBot, rightTop, rightBot;
      // MATLAB default splits:
      // Left (18%): Current Folder
      // Middle: Top (58%) Editor & Figure, Bottom (42%) Command Window
      // Right (22%): Top (60%) Workspace, Bottom (40%) Command History
      ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Left, 0.18f, &left, &mid);
      ImGui::DockBuilderSplitNode(mid, ImGuiDir_Right, 0.25f, &right, &mid);
      ImGui::DockBuilderSplitNode(mid, ImGuiDir_Up, 0.58f, &midTop, &midBot);
      ImGui::DockBuilderSplitNode(right, ImGuiDir_Up, 0.60f, &rightTop, &rightBot);

      ImGui::DockBuilderDockWindow("Current Folder", left);
      ImGui::DockBuilderDockWindow("Editor", midTop);
      ImGui::DockBuilderDockWindow("Figure 1", midTop);
      ImGui::DockBuilderDockWindow("Command Window", midBot);
      ImGui::DockBuilderDockWindow("Workspace", rightTop);
      ImGui::DockBuilderDockWindow("Command History", rightBot);
      ImGui::DockBuilderFinish(dockspace_id);
    }
  }

  ImGui::End();
}

void App::drawToolstrip() {
  if (ImGui::BeginMenuBar()) {
    if (ImGui::BeginMenu("HOME")) {
      if (ImGui::MenuItem("New Script", "Ctrl+N")) {}
      if (ImGui::MenuItem("Clear Workspace")) {
        session_.clear();
        log_.push_back({"Workspace cleared.\n", false});
      }
      if (ImGui::MenuItem("Clear Command Window")) {
        log_.clear();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Reset Desktop Layout")) {
        firstLayout_ = true;
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("EDITOR")) {
      if (ImGui::MenuItem("Run Script", "F5")) {
        executeEditorCode();
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("PLOTS")) {
      if (ImGui::MenuItem("Line Plot (plot)")) {
        executeCommandLine("x = linspace(0, 2*pi, 100); y = sin(x);");
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("ENVIRONMENT")) {
      if (ImGui::MenuItem("GPU Device Info")) {
        executeCommandLine("gpuDevice");
      }
      if (ImGui::MenuItem("OpenMat Version")) {
        executeCommandLine("version");
      }
      ImGui::EndMenu();
    }

    // Right-aligned status info
    float statusWidth = 260.0f;
    ImGui::SameLine(ImGui::GetWindowWidth() - statusWidth);
    ImGui::TextDisabled("Backend: %s", backend::isCudaAvailable() ? "CUDA (Active)" : "CPU (Active)");

    ImGui::EndMenuBar();
  }
}

void App::drawCommandWindow() {
  ImGui::Begin("Command Window");

  float footerHeight = ImGui::GetFrameHeightWithSpacing() + 6.0f;
  ImGui::BeginChild("ScrollRegion", ImVec2(0, -footerHeight), false, ImGuiWindowFlags_HorizontalScrollbar);

  for (const auto& [text, isError] : log_) {
    if (isError) {
      ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(230, 50, 50, 255));
      ImGui::TextUnformatted(text.c_str());
      ImGui::PopStyleColor();
    } else {
      ImGui::TextUnformatted(text.c_str());
    }
  }

  if (scrollToBottom_) {
    ImGui::SetScrollHereY(1.0f);
    scrollToBottom_ = false;
  }
  ImGui::EndChild();

  ImGui::Separator();

  // Command prompt fx >>
  ImGui::AlignTextToFramePadding();
  ImGui::TextColored(ImVec4(0.1f, 0.5f, 0.8f, 1.0f), "fx >>");
  ImGui::SameLine();

  ImGui::PushItemWidth(-1);
  ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue;
  if (ImGui::InputText("##CommandLine", input_, sizeof(input_), inputFlags)) {
    std::string line = input_;
    executeCommandLine(line);
    input_[0] = '\0';
    ImGui::SetKeyboardFocusHere(-1);
  }
  ImGui::PopItemWidth();

  ImGui::End();
}

void App::drawWorkspace() {
  ImGui::Begin("Workspace");

  auto vars = session_.getWorkspaceVariables();

  ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                          ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                          ImGuiTableFlags_Sortable;

  if (ImGui::BeginTable("WorkspaceTable", 5, flags)) {
    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 65.0f);
    ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthFixed, 65.0f);
    ImGui::TableSetupColumn("Device", ImGuiTableColumnFlags_WidthFixed, 55.0f);
    ImGui::TableHeadersRow();

    for (const auto& v : vars) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.name.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.valueStr.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.sizeStr.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.classStr.c_str());
      ImGui::TableNextColumn();
      if (v.deviceStr == "GPU") {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "%s", v.deviceStr.c_str());
      } else {
        ImGui::TextUnformatted(v.deviceStr.c_str());
      }
    }

    ImGui::EndTable();
  }

  ImGui::End();
}

void App::drawCurrentFolder() {
  ImGui::Begin("Current Folder");

  namespace fs = std::filesystem;
  std::error_code ec;
  fs::path currentPath = fs::current_path(ec);

  ImGui::TextDisabled("Path: %s", currentPath.string().c_str());
  ImGui::Separator();

  for (const auto& entry : fs::directory_iterator(currentPath, ec)) {
    std::string filename = entry.path().filename().string();
    bool isDir = entry.is_directory();

    std::string label = (isDir ? "[DIR]  " : "       ") + filename;
    if (ImGui::Selectable(label.c_str())) {
      if (!isDir && entry.path().extension() == ".m") {
        // Load into editor
        std::ifstream f(entry.path());
        if (f.is_open()) {
          std::stringstream buf;
          buf << f.rdbuf();
          std::string content = buf.str();
          if (content.size() < sizeof(editor_) - 1) {
            std::memcpy(editor_, content.c_str(), content.size() + 1);
          }
        }
      }
    }
  }

  ImGui::End();
}

void App::drawEditor() {
  ImGui::Begin("Editor");

  if (ImGui::Button(" Run (F5) ")) {
    executeEditorCode();
  }
  ImGui::SameLine();
  if (ImGui::Button(" Clear Editor ")) {
    editor_[0] = '\0';
  }

  ImGui::Separator();

  if (ImGui::BeginTabBar("EditorTabs")) {
    if (ImGui::BeginTabItem("main.m")) {
      ImGuiInputTextFlags flags = ImGuiInputTextFlags_AllowTabInput;
      ImGui::InputTextMultiline("##SourceCode", editor_, sizeof(editor_), ImVec2(-1, -1), flags);
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }

  // Keyboard shortcut F5 to run
  if (ImGui::IsKeyPressed(ImGuiKey_F5)) {
    executeEditorCode();
  }

  ImGui::End();
}

void App::drawHistory() {
  ImGui::Begin("Command History");

  for (int i = static_cast<int>(history_.size()) - 1; i >= 0; --i) {
    if (ImGui::Selectable(history_[i].c_str())) {
      executeCommandLine(history_[i]);
    }
  }

  ImGui::End();
}

void App::drawFigures() {
  ImGui::Begin("Figure 1", &figureOpen_);

  if (ImPlot::BeginPlot("Plot: OpenMat Visualizer", ImVec2(-1, -1))) {
    ImPlot::SetupAxes("x", "y");
    ImPlot::SetupAxesLimits(0, 4 * 3.14159, -1.2, 1.2, ImPlotCond_Once);

    for (const auto& series : activePlots_) {
      if (!series.x.empty() && series.x.size() == series.y.size()) {
        ImPlot::PlotLine(series.name.c_str(), series.x.data(), series.y.data(), static_cast<int>(series.x.size()));
      }
    }

    ImPlot::EndPlot();
  }

  ImGui::End();
}

void App::executeCommandLine(const std::string& line) {
  if (line.empty()) return;

  log_.push_back({">> " + line + "\n", false});
  history_.push_back(line);

  if (line == "clc") {
    log_.clear();
  } else {
    auto res = session_.eval(line);
    if (!res.output.empty() && !res.suppressed) {
      log_.push_back({res.output, !res.ok});
    }
  }

  // If variables x and y1/y2 were created or modified, update activePlots_
  if (session_.hasVariable("x") && session_.hasVariable("y1")) {
    auto xVar = session_.getVariable("x");
    auto yVar = session_.getVariable("y1");
    if (xVar.numel() > 1 && xVar.numel() == yVar.numel()) {
      PlotSeries ps;
      ps.name = "y1";
      ps.x.resize(xVar.numel());
      ps.y.resize(yVar.numel());
      for (size_t i = 0; i < xVar.numel(); ++i) {
        ps.x[i] = xVar.asArray().getScalar(i);
        ps.y[i] = yVar.asArray().getScalar(i);
      }
      activePlots_.clear();
      activePlots_.push_back(ps);

      if (session_.hasVariable("y2")) {
        auto y2Var = session_.getVariable("y2");
        if (y2Var.numel() == xVar.numel()) {
          PlotSeries ps2;
          ps2.name = "y2";
          ps2.x = ps.x;
          ps2.y.resize(y2Var.numel());
          for (size_t i = 0; i < y2Var.numel(); ++i) {
            ps2.y[i] = y2Var.asArray().getScalar(i);
          }
          activePlots_.push_back(ps2);
        }
      }
    }
  }

  scrollToBottom_ = true;
}

void App::executeEditorCode() {
  log_.push_back({">> run('main.m')\n", false});
  std::istringstream stream(editor_);
  std::string line;
  while (std::getline(stream, line)) {
    if (line.empty() || line[0] == '%') continue;
    auto res = session_.eval(line);
    if (!res.ok) {
      log_.push_back({res.output, true});
      break;
    }
    if (!res.suppressed && !res.output.empty()) {
      log_.push_back({res.output, false});
    }
  }

  // Update plots if x and y1 exist
  if (session_.hasVariable("x") && session_.hasVariable("y1")) {
    executeCommandLine(""); // refresh plots
  }

  scrollToBottom_ = true;
}

} // namespace openmat::ide
