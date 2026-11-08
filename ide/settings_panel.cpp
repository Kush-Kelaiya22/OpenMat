#include "settings_panel.hpp"
#include "imgui.h"
#include "implot.h"
#include "openmat/backend.hpp"

namespace openmat::ide {

SettingsPanel::SettingsPanel() {
  applyTheme(UITheme::DarkMode, nullptr, nullptr, nullptr);
}

void SettingsPanel::applyTheme(UITheme theme, CodeEditor* editor, Plot2D* plot2d, Plot3D* plot3d) {
  currentTheme_ = theme;
  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding = 3.0f;
  style.FrameRounding = 3.0f;
  style.TabRounding = 3.0f;
  style.ScrollbarRounding = 3.0f;

  if (theme == UITheme::DarkMode) {
    ImGui::StyleColorsDark();
    ImPlot::StyleColorsDark();

    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.12f, 0.14f, 1.00f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.16f, 0.18f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.32f, 1.00f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.28f, 0.35f, 0.44f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.22f, 0.26f, 0.32f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.30f, 0.36f, 0.44f, 1.00f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.16f, 0.18f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_TabSelected] = ImVec4(0.00f, 0.48f, 0.80f, 1.00f); // MATLAB Active Blue
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.32f, 0.38f, 0.46f, 1.00f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.17f, 0.20f, 1.00f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.24f, 0.28f, 1.00f);
    style.Colors[ImGuiCol_Text] = ImVec4(0.92f, 0.93f, 0.95f, 1.00f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.24f, 0.26f, 0.30f, 0.80f);

    // High Contrast Visible Grid for ImPlot
    ImPlotStyle& pstyle = ImPlot::GetStyle();
    pstyle.Colors[ImPlotCol_PlotBg] = ImVec4(0.08f, 0.09f, 0.11f, 1.0f);
    pstyle.Colors[ImPlotCol_PlotBorder] = ImVec4(0.35f, 0.38f, 0.45f, 0.85f);
    pstyle.Colors[ImPlotCol_AxisGrid] = ImVec4(0.90f, 0.92f, 0.98f, 0.32f);    // Crisp white/cyan grid
    pstyle.MinorAlpha = 0.40f;
    pstyle.MajorGridSize = ImVec2(1.2f, 1.2f);
    pstyle.Colors[ImPlotCol_AxisText] = ImVec4(0.85f, 0.88f, 0.92f, 1.0f);

    if (editor) editor->setDarkMode(true);
    if (plot2d) plot2d->setDarkMode(true);
    if (plot3d) plot3d->setDarkMode(true);
  } else if (theme == UITheme::Slate) {
    ImGui::StyleColorsClassic();
    ImPlot::StyleColorsClassic();

    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.18f, 0.20f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.35f, 0.45f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.25f, 0.32f, 0.38f, 1.00f);

    ImPlotStyle& pstyle = ImPlot::GetStyle();
    pstyle.Colors[ImPlotCol_AxisGrid] = ImVec4(0.85f, 0.88f, 0.95f, 0.30f);
    pstyle.MinorAlpha = 0.35f;

    if (editor) editor->setDarkMode(true);
    if (plot2d) plot2d->setDarkMode(true);
    if (plot3d) plot3d->setDarkMode(true);
  } else {
    // MATLAB Light
    ImGui::StyleColorsLight();
    ImPlot::StyleColorsLight();

    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.95f, 0.95f, 0.96f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.85f, 0.90f, 0.95f, 1.00f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.78f, 0.86f, 0.94f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.88f, 0.91f, 0.94f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.78f, 0.85f, 0.92f, 1.00f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.88f, 0.90f, 0.92f, 1.00f);
    style.Colors[ImGuiCol_TabSelected] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.94f, 0.96f, 0.98f, 1.00f);

    ImPlotStyle& pstyle = ImPlot::GetStyle();
    pstyle.Colors[ImPlotCol_PlotBg] = ImVec4(0.98f, 0.98f, 0.99f, 1.0f);
    pstyle.Colors[ImPlotCol_PlotBorder] = ImVec4(0.60f, 0.62f, 0.68f, 0.9f);
    pstyle.Colors[ImPlotCol_AxisGrid] = ImVec4(0.20f, 0.22f, 0.28f, 0.32f); // Visible dark grid
    pstyle.MinorAlpha = 0.35f;

    if (editor) editor->setDarkMode(false);
    if (plot2d) plot2d->setDarkMode(false);
    if (plot3d) plot3d->setDarkMode(false);
  }
}

void SettingsPanel::render(bool* p_open, FontManager& fontMgr, CodeEditor& editor, Plot2D& plot2d, Plot3D& plot3d) {
  if (!p_open || !*p_open) return;

  ImGui::SetNextWindowSize(ImVec2(540, 440), ImGuiCond_FirstUseEver);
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
        if (ImGui::SliderFloat("Font Size", &currentSize, 12.0f, 28.0f, "%.0f px")) {
          fontMgr.setFontSize(currentSize);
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

      // Tab 3: Hardware & GPU Acceleration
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

      ImGui::EndTabBar();
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("Close", ImVec2(100, 0))) {
      *p_open = false;
    }
  }
  ImGui::End();
}

} // namespace openmat::ide
