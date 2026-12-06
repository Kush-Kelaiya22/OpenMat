#include "settings_panel.hpp"
#include "ui_theme.hpp"
#include "imgui.h"
#include "implot.h"
#include "openmat/backend.hpp"
#include "openmat/session.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdlib>

namespace openmat::ide {

namespace {

void applyOpenMatTokens(ImGuiStyle& style, ImPlotStyle& pstyle, const OpenMatTheme& t) {
  style.WindowRounding = t.windowRounding;
  style.FrameRounding = t.frameRounding;
  style.PopupRounding = t.popupRounding;
  style.GrabRounding = t.grabRounding;
  style.TabRounding = t.tabRounding;
  style.ScrollbarRounding = t.scrollbarRounding;
  style.ScrollbarSize = t.scrollbarSize;
  style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
  style.WindowPadding = t.windowPadding;
  style.FramePadding = t.framePadding;
  style.ItemSpacing = t.itemSpacing;
  style.CellPadding = t.cellPadding;
  style.WindowBorderSize = t.windowBorderSize;
  style.FrameBorderSize = t.frameBorderSize;
  style.TabBorderSize = t.tabBorderSize;
  style.WindowMinSize = t.windowMinSize;

  style.Colors[ImGuiCol_WindowBg] = t.windowBg;
  style.Colors[ImGuiCol_MenuBarBg] = t.menuBarBg;
  style.Colors[ImGuiCol_TitleBg] = t.titleBg;
  style.Colors[ImGuiCol_TitleBgActive] = t.titleBgActive;
  style.Colors[ImGuiCol_Header] = t.header;
  style.Colors[ImGuiCol_HeaderHovered] = t.headerHovered;
  style.Colors[ImGuiCol_Button] = t.button;
  style.Colors[ImGuiCol_ButtonHovered] = t.buttonHovered;
  style.Colors[ImGuiCol_Tab] = t.tab;
  style.Colors[ImGuiCol_TabSelected] = t.tabSelected;
  style.Colors[ImGuiCol_TabHovered] = t.tabHovered;
  style.Colors[ImGuiCol_FrameBg] = t.frameBg;
  style.Colors[ImGuiCol_FrameBgHovered] = t.frameBgHovered;
  style.Colors[ImGuiCol_Text] = t.textPrimary;
  style.Colors[ImGuiCol_Border] = t.border;
  style.Colors[ImGuiCol_Separator] = t.separator;
  style.Colors[ImGuiCol_TableHeaderBg] = t.tableHeaderBg;
  style.Colors[ImGuiCol_TableRowBgAlt] = t.tableRowBgAlt;
  style.Colors[ImGuiCol_PopupBg] = t.popupBg;
  style.Colors[ImGuiCol_SliderGrab] = t.sliderGrab;
  style.Colors[ImGuiCol_SliderGrabActive] = t.sliderGrabActive;
  style.Colors[ImGuiCol_CheckMark] = t.checkMark;
  style.Colors[ImGuiCol_ScrollbarBg] = t.scrollbarBg;
  style.Colors[ImGuiCol_ScrollbarGrab] = t.scrollbarGrab;
  style.Colors[ImGuiCol_ResizeGrip] = t.resizeGrip;
  style.Colors[ImGuiCol_DockingPreview] = t.dockingPreview;
  style.Colors[ImGuiCol_TabDimmed] = t.tabDimmed;
  style.Colors[ImGuiCol_TabDimmedSelected] = t.tabDimmedSelected;

  pstyle.Colors[ImPlotCol_PlotBg] = t.plotBg;
  pstyle.Colors[ImPlotCol_PlotBorder] = t.plotBorder;
  pstyle.Colors[ImPlotCol_AxisGrid] = t.plotAxisGrid;
  pstyle.MinorAlpha = t.plotMinorAlpha;
  pstyle.MajorGridSize = t.plotMajorGridSize;
  pstyle.Colors[ImPlotCol_AxisText] = t.plotAxisText;
}

} // namespace

SettingsPanel::SettingsPanel() {
  applyTheme(UITheme::DarkMode, nullptr, nullptr, nullptr);
}

void SettingsPanel::applyTheme(UITheme theme, CodeEditor* editor, Plot2D* plot2d, Plot3D* plot3d) {
  currentTheme_ = theme;
  ImGuiStyle& style = ImGui::GetStyle();
  ImPlotStyle& pstyle = ImPlot::GetStyle();

  if (theme == UITheme::DarkMode) {
    ImGui::StyleColorsDark();
    ImPlot::StyleColorsDark();
    applyOpenMatTokens(style, pstyle, obsidianProTheme());

    if (editor) editor->setDarkMode(true);
    if (plot2d) plot2d->setDarkMode(true);
    if (plot3d) plot3d->setDarkMode(true);
  } else if (theme == UITheme::Slate) {
    ImGui::StyleColorsClassic();
    ImPlot::StyleColorsClassic();
    applyOpenMatTokens(style, pstyle, obsidianProTheme());

    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.18f, 0.20f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.35f, 0.45f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.25f, 0.32f, 0.38f, 1.00f);

    if (editor) editor->setDarkMode(true);
    if (plot2d) plot2d->setDarkMode(true);
    if (plot3d) plot3d->setDarkMode(true);
  } else {
    ImGui::StyleColorsLight();
    ImPlot::StyleColorsLight();
    applyOpenMatTokens(style, pstyle, studioLightTheme());

    if (editor) editor->setDarkMode(false);
    if (plot2d) plot2d->setDarkMode(false);
    if (plot3d) plot3d->setDarkMode(false);
  }
}

void SettingsPanel::render(bool* p_open, FontManager& fontMgr, CodeEditor& editor, Plot2D& plot2d, Plot3D& plot3d, openmat::Session* session) {
  if (!p_open || !*p_open) return;

  ImGui::SetNextWindowSize(ImVec2(560, 480), ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowSizeConstraints(ImVec2(420.0f, 340.0f), ImVec2(1920.0f, 1080.0f));
  if (ImGui::Begin("Preferences & Settings", p_open)) {
    if (ImGui::BeginTabBar("SettingsTabs")) {
      // Tab 1: Fonts & Appearance
      if (ImGui::BeginTabItem("Fonts & UI")) {
        ImGui::Spacing();
        ImGui::TextUnformatted("Application Font:");

        const auto& fonts = fontMgr.availableFonts();
        int currentFont = fontMgr.selectedFontIndex();
        std::string previewName = currentFont < static_cast<int>(fonts.size())
                                      ? fonts[currentFont].displayName
                                      : "Default";

        if (ImGui::BeginCombo("##FontFamily", previewName.c_str())) {
          for (int i = 0; i < static_cast<int>(fonts.size()); ++i) {
            bool isSelected = (currentFont == i);
            if (ImGui::Selectable(fonts[i].displayName.c_str(), isSelected)) {
              fontMgr.setSelectedFont(i);
            }
            if (isSelected) ImGui::SetItemDefaultFocus();
          }
          ImGui::EndCombo();
        }

        ImGui::Spacing();
        float currentSize = fontMgr.fontSize();
        if (ImGui::SliderFloat("Font Size", &currentSize, 11.0f, 28.0f, "%.0f px")) {
          fontMgr.setFontSize(currentSize);
        }

        ImGui::Spacing();
        float currentScale = ImGui::GetIO().FontGlobalScale;
        if (ImGui::SliderFloat("Global UI & Font Scale", &currentScale, 0.75f, 2.0f, "%.2fx")) {
          ImGui::GetIO().FontGlobalScale = currentScale;
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("Color Theme:");
        const char* themes[] = {"Dark Mode", "MATLAB Light", "Slate Classic"};
        int themeIdx = static_cast<int>(currentTheme_);
        if (ImGui::Combo("##ThemeCombo", &themeIdx, themes, 3)) {
          applyTheme(static_cast<UITheme>(themeIdx), &editor, &plot2d, &plot3d);
        }

        ImGui::EndTabItem();
      }

      // Tab 2: Editor Preferences
      if (ImGui::BeginTabItem("Editor")) {
        ImGui::Spacing();
        ImGui::Checkbox("Show Line Numbers", &editor.showLineNumbers);
        editor.setShowLineNumbers(editor.showLineNumbers);

        ImGui::Checkbox("Highlight Active Line", &editor.highlightCurrentLine);
        ImGui::SliderInt("Tab Indentation Width", &editor.tabWidth, 2, 8);
        ImGui::EndTabItem();
      }

      // Tab 3: Plots & Retention Mode
      if (ImGui::BeginTabItem("Plots & Figures")) {
        ImGui::Spacing();
        ImGui::TextUnformatted("Plot Line & Surface Retention Mode:");
        ImGui::Spacing();

        bool currentHold = session ? session->isHoldOn() : plot2d.holdState;
        int retentionMode = currentHold ? 1 : 0;

        if (ImGui::RadioButton("Draw new line / replace previous plot (hold off)", &retentionMode, 0)) {
          if (session) session->setHoldOn(false);
          plot2d.holdState = false;
          plot3d.holdState = false;
        }
        if (ImGui::RadioButton("Retain previously generated plots & lines (hold on)", &retentionMode, 1)) {
          if (session) session->setHoldOn(true);
          plot2d.holdState = true;
          plot3d.holdState = true;
        }

        ImGui::TextDisabled("Controls whether running a script or command again keeps existing plotted lines\nor clears the figure window before rendering the new plot.");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("2D Plot Defaults:");
        ImGui::Checkbox("2D Grid Lines Visible", &plot2d.showGrid);
        ImGui::SliderFloat("Default Line Thickness", &plot2d.defaultThickness, 1.0f, 5.0f, "%.1f px");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("3D Visualization Defaults:");
        if (ImGui::BeginTable("Plot3DOptionsGrid", 2, ImGuiTableFlags_SizingStretchSame)) {
          ImGui::TableNextRow();
          ImGui::TableNextColumn(); ImGui::Checkbox("3 Dynamic Backdrop Planes", &plot3d.showBackdropPlanes);
          ImGui::TableNextColumn(); ImGui::Checkbox("Backdrop Acrylic Fill", &plot3d.showPlaneFills);
          ImGui::TableNextRow();
          ImGui::TableNextColumn(); ImGui::Checkbox("Dynamic Plane Tick Numbers", &plot3d.showPlaneNumbers);
          ImGui::TableNextColumn(); ImGui::Checkbox("3D Grid Lines Visible", &plot3d.showGrid);
          ImGui::TableNextRow();
          ImGui::TableNextColumn(); ImGui::Checkbox("3D Bounding Box", &plot3d.showBox);
          ImGui::TableNextColumn(); ImGui::Checkbox("Lighting", &plot3d.enableLighting);
          ImGui::TableNextRow();
          ImGui::TableNextColumn(); ImGui::Checkbox("Show 3D Orientation Triad", &plot3d.showTriad);
          ImGui::TableNextColumn(); ImGui::Checkbox("Show Value Colorbar", &plot3d.showColorbar);
          ImGui::TableNextRow();
          ImGui::TableNextColumn(); ImGui::Checkbox("Desmos 3D Origin Axes", &plot3d.desmosStyleAxes);
          ImGui::TableNextColumn(); ImGui::Checkbox("Desmos Specular Gloss", &plot3d.specularGloss);
          ImGui::EndTable();
        }

        int cmapIdx = static_cast<int>(plot3d.colormap);
        const char* cmapNames[] = {"Parula", "Jet", "Viridis", "Hot", "Cool", "Plasma", "Turbo", "Desmos", "Desmos Sunset"};
        if (ImGui::Combo("3D Colormap", &cmapIdx, cmapNames, 9)) {
          plot3d.colormap = static_cast<Colormap>(cmapIdx);
        }

        ImGui::SliderFloat("3D Vertical Exaggeration (Z-Scale)", &plot3d.zScale, 0.2f, 3.0f, "%.1fx");
        ImGui::SliderFloat("Surface Opacity (Alpha)", &plot3d.surfaceAlpha, 0.3f, 1.0f, "%.2f");

        ImGui::EndTabItem();
      }

      // Tab 4: Hardware & GPU Acceleration
      if (ImGui::BeginTabItem("Hardware & Compute")) {
        ImGui::Spacing();
        ImGui::Text("Active Compute Engine: %s", backend::getDeviceDescription().c_str());

        bool cudaAvailable = backend::isCudaAvailable();
        ImGui::Spacing();
        if (cudaAvailable) {
          ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.3f, 1.0f), "[OK] Dynamic CUDA Runtime Detected");
          bool autoGpu = backend::isAutoGpuEnabled();
          if (ImGui::Checkbox("Auto-offload large array operations to GPU (>= 65,536 elements)", &autoGpu)) {
            backend::setAutoGpuEnabled(autoGpu);
          }
        } else {
          ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.2f, 1.0f), "[INFO] Running on High-Performance Multi-Threaded Host CPU");
          ImGui::TextWrapped("No dedicated CUDA driver runtime was found on the system path. All linear algebra operations run using optimized SIMD CPU AVX/FMA routines.");
        }

        ImGui::EndTabItem();
      }

      // Tab 5: Keyboard Shortcuts & Function Keys
      if (ImGui::BeginTabItem("Keyboard Shortcuts")) {
        ImGui::Spacing();
        ImGui::TextDisabled("Quick Reference Guide for all Function Keys and Application Shortcuts:");
        ImGui::Spacing();

        struct ShortcutInfo {
          const char* key;
          const char* action;
          const char* category;
          const char* description;
        };

        static const ShortcutInfo shortcuts[] = {
          {"F1", "Help & Shortcuts", "General", "Open Keyboard Shortcuts and Help cheat sheet"},
          {"F5", "Run Script", "Execution", "Execute the entire active script in Command Window"},
          {"F9", "Evaluate Selection", "Execution", "Evaluate selected code or current line in Command Window"},
          {"F10", "Toggle 2D/3D Plot", "Graphics", "Toggle between 2D Figure and 3D View windows"},
          {"F11", "Fullscreen / Maximize", "Window", "Toggle full layout / maximize window"},
          {"F12", "Toggle Breakpoint", "Editor", "Toggle visual breakpoint on current cursor line"},
          {"Ctrl+N", "New Script", "File", "Create a new blank MATLAB script buffer"},
          {"Ctrl+O", "Open Script", "File", "Open a MATLAB .m script from the workspace"},
          {"Ctrl+S", "Save Script", "File", "Save current editor code to disk"},
          {"Ctrl+L", "Clear Terminal", "Terminal", "Clear Command Window buffer (equivalent to 'clc')"},
          {"Ctrl+Enter", "Run Line/Selection", "Execution", "Execute selection or current line in terminal"},
          {"Ctrl+,", "Preferences", "General", "Open Preferences & Settings dialog"},
          {"Ctrl+Shift+D", "Toggle Dark Mode", "Appearance", "Switch between Dark Mode and Light Theme"},
          {"Ctrl+Shift+G", "Toggle Grid", "Graphics", "Toggle grid lines on active 2D/3D visualization"},
          {"Ctrl+Shift+L", "Reset Layout", "Window", "Reset all dockable panels to default MATLAB layout"},
          {"Ctrl+=", "Increase Font Size", "Appearance", "Increase application font size by 1 px"},
          {"Ctrl+-", "Decrease Font Size", "Appearance", "Decrease application font size by 1 px"},
        };

        float tableHeight = ImGui::GetContentRegionAvail().y - 20.0f;
        if (tableHeight < 150.0f) tableHeight = 150.0f;

        ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                     ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                                     ImGuiTableFlags_ScrollX;
        if (ImGui::BeginTable("ShortcutsTable", 4, tableFlags, ImVec2(0, tableHeight))) {
          ImGui::TableSetupColumn("Key / Shortcut", ImGuiTableColumnFlags_WidthFixed, 105.0f);
          ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 135.0f);
          ImGui::TableSetupColumn("Category", ImGuiTableColumnFlags_WidthFixed, 80.0f);
          ImGui::TableSetupColumn("Description", ImGuiTableColumnFlags_WidthStretch, 180.0f);
          ImGui::TableHeadersRow();

          for (const auto& s : shortcuts) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextColored(ImVec4(0.3f, 0.75f, 1.0f, 1.0f), "%s", s.key);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(s.action);
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", s.category);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(s.description);
          }
          ImGui::EndTable();
        }

        ImGui::EndTabItem();
      }

      ImGui::EndTabBar();
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("Save Settings", ImVec2(120, 0))) {
      saveSettings(fontMgr, editor, plot2d, plot3d);
    }
    ImGui::SameLine();
    if (ImGui::Button("Close", ImVec2(100, 0))) {
      saveSettings(fontMgr, editor, plot2d, plot3d);
      *p_open = false;
    }
  }
  ImGui::End();
}

std::string SettingsPanel::getUserDataDir() {
  std::filesystem::path base;
#ifdef _WIN32
  if (const char* up = std::getenv("USERPROFILE")) {
    base = std::filesystem::path(up) / "Documents" / "OpenMat";
  } else {
    base = std::filesystem::current_path() / "OpenMatUser";
  }
#else
  if (const char* hm = std::getenv("HOME")) {
    base = std::filesystem::path(hm) / "OpenMat";
  } else {
    base = std::filesystem::current_path() / "OpenMatUser";
  }
#endif
  std::error_code ec;
  std::filesystem::create_directories(base, ec);
  std::filesystem::create_directories(base / "scripts", ec);
  return base.string();
}

std::string SettingsPanel::getUserScriptsDir() {
  return (std::filesystem::path(getUserDataDir()) / "scripts").string();
}

bool SettingsPanel::saveSettings(const FontManager& fontMgr, const CodeEditor& editor,
                                 const Plot2D& plot2d, const Plot3D& plot3d) const {
  std::filesystem::path cfgPath = std::filesystem::path(getUserDataDir()) / "settings.ini";
  std::ofstream out(cfgPath);
  if (!out.is_open()) return false;

  out << "theme=" << static_cast<int>(currentTheme_) << "\n";
  out << "fontIndex=" << fontMgr.selectedFontIndex() << "\n";
  out << "fontSize=" << fontMgr.fontSize() << "\n";
  out << "uiScale=" << ImGui::GetIO().FontGlobalScale << "\n";
  out << "showLineNumbers=" << (editor.showLineNumbers ? 1 : 0) << "\n";
  out << "tabWidth=" << editor.tabWidth << "\n";
  out << "grid2d=" << (plot2d.showGrid ? 1 : 0) << "\n";
  out << "thickness2d=" << plot2d.defaultThickness << "\n";
  out << "colormap3d=" << static_cast<int>(plot3d.colormap) << "\n";
  out << "zScale3d=" << plot3d.zScale << "\n";
  out << "alpha3d=" << plot3d.surfaceAlpha << "\n";
  out << "autoGpu=" << (backend::isAutoGpuEnabled() ? 1 : 0) << "\n";
  return out.good();
}

bool SettingsPanel::loadSettings(FontManager& fontMgr, CodeEditor& editor,
                                 Plot2D& plot2d, Plot3D& plot3d) {
  std::filesystem::path cfgPath = std::filesystem::path(getUserDataDir()) / "settings.ini";
  std::ifstream in(cfgPath);
  if (!in.is_open()) return false;

  std::string line;
  int themeVal = static_cast<int>(currentTheme_);
  while (std::getline(in, line)) {
    size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    std::string k = line.substr(0, eq);
    std::string v = line.substr(eq + 1);
    try {
      if (k == "theme") themeVal = std::stoi(v);
      else if (k == "fontIndex") fontMgr.setSelectedFont(std::stoi(v));
      else if (k == "fontSize") fontMgr.setFontSize(std::stof(v));
      else if (k == "uiScale") ImGui::GetIO().FontGlobalScale = std::stof(v);
      else if (k == "showLineNumbers") { editor.showLineNumbers = (std::stoi(v) != 0); editor.setShowLineNumbers(editor.showLineNumbers); }
      else if (k == "tabWidth") editor.tabWidth = std::stoi(v);
      else if (k == "grid2d") plot2d.showGrid = (std::stoi(v) != 0);
      else if (k == "thickness2d") plot2d.defaultThickness = std::stof(v);
      else if (k == "colormap3d") plot3d.colormap = static_cast<Colormap>(std::stoi(v));
      else if (k == "zScale3d") plot3d.zScale = std::stof(v);
      else if (k == "alpha3d") plot3d.surfaceAlpha = std::stof(v);
      else if (k == "autoGpu") backend::setAutoGpuEnabled(std::stoi(v) != 0);
    } catch (...) {}
  }
  applyTheme(static_cast<UITheme>(themeVal), &editor, &plot2d, &plot3d);
  return true;
}

} // namespace openmat::ide
