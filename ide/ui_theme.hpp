#pragma once
#include "imgui.h"

namespace openmat::ide {

struct OpenMatTheme {
  const char* name;
  bool isDark;

  // Surface hierarchy
  ImVec4 windowBg;
  ImVec4 menuBarBg;
  ImVec4 titleBg;
  ImVec4 titleBgActive;
  ImVec4 popupBg;
  ImVec4 frameBg;
  ImVec4 frameBgHovered;
  ImVec4 tableHeaderBg;
  ImVec4 tableRowBgAlt;
  ImVec4 scrollbarBg;
  ImVec4 scrollbarGrab;

  // Primary accent (MATLAB Blue #0072BD) & interactive
  ImVec4 accent;
  ImVec4 accentHovered;
  ImVec4 accentActive;
  ImVec4 header;
  ImVec4 headerHovered;
  ImVec4 button;
  ImVec4 buttonHovered;
  ImVec4 tab;
  ImVec4 tabSelected;
  ImVec4 tabHovered;
  ImVec4 tabDimmed;
  ImVec4 tabDimmedSelected;
  ImVec4 sliderGrab;
  ImVec4 sliderGrabActive;
  ImVec4 checkMark;
  ImVec4 resizeGrip;
  ImVec4 dockingPreview;

  // Crisp 1px borders & separators
  ImVec4 border;
  ImVec4 separator;

  // Text & semantic colors
  ImVec4 textPrimary;
  ImVec4 textMuted;
  ImVec4 textOnAccent;
  ImVec4 success;
  ImVec4 warning;
  ImVec4 error;
  ImVec4 info;

  // ImPlot tokens
  ImVec4 plotBg;
  ImVec4 plotBorder;
  ImVec4 plotAxisGrid;
  ImVec4 plotAxisText;
  float plotMinorAlpha;
  ImVec2 plotMajorGridSize;

  // Spacing, rounding & border constants
  float windowRounding = 4.0f;
  float frameRounding = 3.0f;
  float popupRounding = 4.0f;
  float grabRounding = 3.0f;
  float tabRounding = 3.0f;
  float scrollbarRounding = 3.0f;
  float scrollbarSize = 12.0f;
  float windowBorderSize = 1.0f;
  float frameBorderSize = 1.0f;
  float tabBorderSize = 0.0f;
  float pillRounding = 10.0f;
  ImVec2 windowPadding = ImVec2(8.0f, 6.0f);
  ImVec2 framePadding = ImVec2(6.0f, 4.0f);
  ImVec2 itemSpacing = ImVec2(6.0f, 5.0f);
  ImVec2 cellPadding = ImVec2(6.0f, 3.0f);
  ImVec2 windowMinSize = ImVec2(160.0f, 90.0f);
};

inline const OpenMatTheme& obsidianProTheme() {
  static const OpenMatTheme t{
      "Obsidian Pro",
      true,
      // Surface hierarchy
      ImVec4(0.11f, 0.12f, 0.14f, 1.00f), // windowBg
      ImVec4(0.14f, 0.15f, 0.18f, 1.00f), // menuBarBg
      ImVec4(0.13f, 0.14f, 0.17f, 1.00f), // titleBg
      ImVec4(0.17f, 0.20f, 0.25f, 1.00f), // titleBgActive
      ImVec4(0.13f, 0.15f, 0.18f, 0.98f), // popupBg
      ImVec4(0.16f, 0.18f, 0.21f, 1.00f), // frameBg
      ImVec4(0.21f, 0.24f, 0.28f, 1.00f), // frameBgHovered
      ImVec4(0.17f, 0.19f, 0.23f, 1.00f), // tableHeaderBg
      ImVec4(1.00f, 1.00f, 1.00f, 0.03f), // tableRowBgAlt
      ImVec4(0.09f, 0.10f, 0.12f, 0.85f), // scrollbarBg
      ImVec4(0.28f, 0.31f, 0.36f, 0.90f), // scrollbarGrab
      // Primary accent (#0072BD) & interactive
      ImVec4(0.00f, 0.447f, 0.741f, 1.00f), // accent
      ImVec4(0.12f, 0.54f, 0.84f, 1.00f),   // accentHovered
      ImVec4(0.00f, 0.38f, 0.64f, 1.00f),   // accentActive
      ImVec4(0.19f, 0.23f, 0.29f, 1.00f),   // header
      ImVec4(0.25f, 0.31f, 0.39f, 1.00f),   // headerHovered
      ImVec4(0.19f, 0.22f, 0.27f, 1.00f),   // button
      ImVec4(0.26f, 0.32f, 0.40f, 1.00f),   // buttonHovered
      ImVec4(0.14f, 0.16f, 0.19f, 1.00f),   // tab
      ImVec4(0.00f, 0.447f, 0.741f, 1.00f), // tabSelected
      ImVec4(0.26f, 0.32f, 0.40f, 1.00f),   // tabHovered
      ImVec4(0.12f, 0.13f, 0.16f, 1.00f),   // tabDimmed
      ImVec4(0.16f, 0.22f, 0.30f, 1.00f),   // tabDimmedSelected
      ImVec4(0.00f, 0.447f, 0.741f, 0.90f), // sliderGrab
      ImVec4(0.15f, 0.58f, 0.88f, 1.00f),   // sliderGrabActive
      ImVec4(0.22f, 0.68f, 0.96f, 1.00f),   // checkMark
      ImVec4(0.30f, 0.34f, 0.40f, 0.40f),   // resizeGrip
      ImVec4(0.00f, 0.447f, 0.741f, 0.55f), // dockingPreview
      // Crisp 1px borders & separators
      ImVec4(0.24f, 0.27f, 0.32f, 0.90f), // border
      ImVec4(0.25f, 0.28f, 0.33f, 0.90f), // separator
      // Text & semantic colors
      ImVec4(0.88f, 0.90f, 0.92f, 1.00f), // textPrimary
      ImVec4(0.58f, 0.62f, 0.68f, 1.00f), // textMuted
      ImVec4(1.00f, 1.00f, 1.00f, 1.00f), // textOnAccent
      ImVec4(0.22f, 0.75f, 0.45f, 1.00f), // success
      ImVec4(0.95f, 0.70f, 0.20f, 1.00f), // warning
      ImVec4(0.92f, 0.32f, 0.32f, 1.00f), // error
      ImVec4(0.25f, 0.65f, 0.95f, 1.00f), // info
      // ImPlot tokens
      ImVec4(0.09f, 0.10f, 0.12f, 1.00f), // plotBg
      ImVec4(0.35f, 0.38f, 0.44f, 0.85f), // plotBorder
      ImVec4(0.85f, 0.88f, 0.92f, 0.28f), // plotAxisGrid
      ImVec4(0.84f, 0.86f, 0.90f, 1.00f), // plotAxisText
      0.35f,                              // plotMinorAlpha
      ImVec2(1.2f, 1.2f)                  // plotMajorGridSize
  };
  return t;
}

inline const OpenMatTheme& studioLightTheme() {
  static const OpenMatTheme t{
      "Studio Light",
      false,
      // Surface hierarchy
      ImVec4(0.94f, 0.95f, 0.96f, 1.00f), // windowBg
      ImVec4(0.90f, 0.91f, 0.93f, 1.00f), // menuBarBg
      ImVec4(0.88f, 0.89f, 0.91f, 1.00f), // titleBg
      ImVec4(0.81f, 0.87f, 0.95f, 1.00f), // titleBgActive
      ImVec4(0.99f, 0.99f, 1.00f, 0.98f), // popupBg
      ImVec4(1.00f, 1.00f, 1.00f, 1.00f), // frameBg
      ImVec4(0.96f, 0.98f, 1.00f, 1.00f), // frameBgHovered
      ImVec4(0.88f, 0.90f, 0.94f, 1.00f), // tableHeaderBg
      ImVec4(0.00f, 0.00f, 0.00f, 0.025f),// tableRowBgAlt
      ImVec4(0.91f, 0.92f, 0.94f, 0.90f), // scrollbarBg
      ImVec4(0.72f, 0.75f, 0.80f, 0.90f), // scrollbarGrab
      // Primary accent (#0072BD) & interactive
      ImVec4(0.00f, 0.447f, 0.741f, 1.00f), // accent
      ImVec4(0.08f, 0.52f, 0.82f, 1.00f),   // accentHovered
      ImVec4(0.00f, 0.38f, 0.64f, 1.00f),   // accentActive
      ImVec4(0.84f, 0.89f, 0.95f, 1.00f),   // header
      ImVec4(0.76f, 0.85f, 0.94f, 1.00f),   // headerHovered
      ImVec4(0.92f, 0.93f, 0.95f, 1.00f),   // button
      ImVec4(0.82f, 0.88f, 0.96f, 1.00f),   // buttonHovered
      ImVec4(0.87f, 0.89f, 0.92f, 1.00f),   // tab
      ImVec4(1.00f, 1.00f, 1.00f, 1.00f),   // tabSelected
      ImVec4(0.93f, 0.95f, 0.98f, 1.00f),   // tabHovered
      ImVec4(0.85f, 0.87f, 0.90f, 1.00f),   // tabDimmed
      ImVec4(0.93f, 0.95f, 0.98f, 1.00f),   // tabDimmedSelected
      ImVec4(0.00f, 0.447f, 0.741f, 0.85f), // sliderGrab
      ImVec4(0.00f, 0.38f, 0.64f, 1.00f),   // sliderGrabActive
      ImVec4(0.00f, 0.447f, 0.741f, 1.00f), // checkMark
      ImVec4(0.65f, 0.70f, 0.78f, 0.45f),   // resizeGrip
      ImVec4(0.00f, 0.447f, 0.741f, 0.35f), // dockingPreview
      // Crisp 1px borders & separators
      ImVec4(0.78f, 0.80f, 0.84f, 0.90f), // border
      ImVec4(0.80f, 0.82f, 0.86f, 0.90f), // separator
      // Text & semantic colors
      ImVec4(0.12f, 0.12f, 0.14f, 1.00f), // textPrimary
      ImVec4(0.42f, 0.45f, 0.50f, 1.00f), // textMuted
      ImVec4(1.00f, 1.00f, 1.00f, 1.00f), // textOnAccent
      ImVec4(0.10f, 0.58f, 0.30f, 1.00f), // success
      ImVec4(0.80f, 0.52f, 0.05f, 1.00f), // warning
      ImVec4(0.80f, 0.18f, 0.18f, 1.00f), // error
      ImVec4(0.00f, 0.447f, 0.741f, 1.00f), // info
      // ImPlot tokens
      ImVec4(1.00f, 1.00f, 1.00f, 1.00f), // plotBg
      ImVec4(0.60f, 0.62f, 0.68f, 0.90f), // plotBorder
      ImVec4(0.20f, 0.22f, 0.28f, 0.28f), // plotAxisGrid
      ImVec4(0.12f, 0.12f, 0.12f, 1.00f), // plotAxisText
      0.35f,                              // plotMinorAlpha
      ImVec2(1.0f, 1.0f)                  // plotMajorGridSize
  };
  return t;
}

inline const OpenMatTheme& getThemeTokens(bool isDark) {
  return isDark ? obsidianProTheme() : studioLightTheme();
}

} // namespace openmat::ide
