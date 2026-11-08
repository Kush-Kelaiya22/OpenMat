#include "settings_panel.hpp"
#include "imgui.h"
#include "implot.h"
#include "openmat/backend.hpp"

namespace openmat::ide {

SettingsPanel::SettingsPanel() {
  applyTheme(UITheme::MatlabLight, nullptr);
}

void SettingsPanel::applyTheme(UITheme theme, CodeEditor* editor) {
  currentTheme_ = theme;
  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding = 3.0f;
  style.FrameRounding = 3.0f;
  style.TabRounding = 3.0f;
  style.ScrollbarRounding = 3.0f;

  if (theme == UITheme::DarkMode) {
    ImGui::StyleColorsDark();
    ImPlot::StyleColorsDark();

    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.32f, 1.00f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.28f, 0.35f, 0.44f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.22f, 0.26f, 0.32f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.30f, 0.36f, 0.44f, 1.00f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.16f, 0.18f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_TabSelected] = ImVec4(0.24f, 0.28f, 0.34f, 1.00f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.32f, 0.38f, 0.46f, 1.00f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.24f, 0.24f, 0.28f, 1.00f);
    style.Colors[ImGuiCol_Text] = ImVec4(0.92f, 0.92f, 0.94f, 1.00f);

    if (editor) editor->setDarkMode(true);
  } else if (theme == UITheme::Slate) {
    ImGui::StyleColorsClassic();
    ImPlot::StyleColorsClassic();

    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.18f, 0.20f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.35f, 0.45f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.25f, 0.32f, 0.38f, 1.00f);

    if (editor) editor->setDarkMode(true);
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

    if (editor) editor->setDarkMode(false);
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
        const char* themes[] = {"MATLAB Light", "Modern Dark", "Slate Technical"};
        int themeIdx = static_cast<int>(currentTheme_);
        if (ImGui::Combo("##ThemeCombo", &themeIdx, themes, 3)) {
          applyTheme(static_cast<UITheme>(themeIdx), &editor);
        }

        ImGui::EndTabItem();
      }

      // Tab 2: Editor Options
      if (ImGui::BeginTabItem("Editor")) {
        ImGui::Spacing();
        ImGui::Checkbox("Show Line Numbers", &editor.showLineNumbers);
        ImGui::Checkbox("Highlight Current Line", &editor.highlightCurrentLine);

        ImGui::Spacing();
        ImGui::SetNextItemWidth(120.0f);
        const char* tabSizes[] = {"2 Spaces", "4 Spaces", "8 Spaces"};
        int tabIdx = (editor.tabWidth == 2 ? 0 : (editor.tabWidth == 8 ? 2 : 1));
        if (ImGui::Combo("Tab Width", &tabIdx, tabSizes, 3)) {
          editor.tabWidth = (tabIdx == 0 ? 2 : (tabIdx == 2 ? 8 : 4));
        }

        ImGui::EndTabItem();
      }

      // Tab 3: Plotting & Graphics
      if (ImGui::BeginTabItem("Plotting")) {
        ImGui::Spacing();
        ImGui::TextUnformatted("2D Plot Options:");
        ImGui::SliderFloat("Default Line Width", &plot2d.defaultThickness, 1.0f, 8.0f, "%.1f px");
        ImGui::Checkbox("Auto-Detect Intersections", &plot2d.showIntersections);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("3D Visualization Options:");
        const char* colormaps[] = {"Parula (MATLAB default)", "Jet", "Viridis", "Hot"};
        int cmapIdx = static_cast<int>(plot3d.colormap);
        if (ImGui::Combo("3D Colormap", &cmapIdx, colormaps, 4)) {
          plot3d.colormap = static_cast<Colormap>(cmapIdx);
        }

        const char* modes[] = {"Surface (Shaded)", "Wireframe (Mesh)", "Point Cloud"};
        int modeIdx = static_cast<int>(plot3d.mode);
        if (ImGui::Combo("Default 3D Mode", &modeIdx, modes, 3)) {
          plot3d.mode = static_cast<Plot3DMode>(modeIdx);
        }

        ImGui::EndTabItem();
      }

      // Tab 4: Hardware & GPU
      if (ImGui::BeginTabItem("Hardware & GPU")) {
        ImGui::Spacing();
        auto dev = backend::getDeviceInfo();
        ImGui::Text("Active Backend: %s", dev.hasCuda ? "NVIDIA CUDA (Active)" : "CPU (Active)");
        ImGui::Text("Device Name:    %s", dev.deviceName.c_str());
        if (dev.hasCuda) {
          ImGui::Text("Total VRAM:     %zu MB", dev.totalMemoryBytes / (1024 * 1024));
        }

        ImGui::Spacing();
        bool autoGpu = backend::isAutoGpuEnabled();
        if (ImGui::Checkbox("Auto-Offload Large Workloads to GPU", &autoGpu)) {
          backend::setAutoGpuEnabled(autoGpu);
        }
        ImGui::TextDisabled("When enabled, matrix operations exceeding 65,536 elements automatically run on the GPU.");

        ImGui::EndTabItem();
      }

      ImGui::EndTabBar();
    }
  }
  ImGui::End();
}

} // namespace openmat::ide
