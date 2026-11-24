#pragma once
#include "imgui.h"

namespace openmat::ide {

// Measures whether placing an item of width `nextItemWidth` on the same line fits
// inside the current window's content region; if so, calls ImGui::SameLine().
inline void wrapSameLine(float nextItemWidth) {
  float itemRight = ImGui::GetItemRectMax().x;
  float spacing = ImGui::GetStyle().ItemSpacing.x;
  float windowRight = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
  if (itemRight + spacing + nextItemWidth <= windowRight) {
    ImGui::SameLine();
  }
}

// Calculates exact button width including frame padding.
inline float calcButtonWidth(const char* label) {
  return ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2.0f + 2.0f;
}

// Renders a toolbar button that automatically wraps to the next line when narrow.
inline bool toolbarButton(const char* label, bool firstInRow = false, const char* tooltip = nullptr) {
  if (!firstInRow) {
    wrapSameLine(calcButtonWidth(label));
  }
  bool clicked = ImGui::Button(label);
  if (tooltip && ImGui::IsItemHovered()) {
    ImGui::SetTooltip("%s", tooltip);
  }
  return clicked;
}

} // namespace openmat::ide
