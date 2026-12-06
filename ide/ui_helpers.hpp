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

// Renders a crisp 1px vertical divider between ribbon/toolbar groups.
inline void ribbonDivider(float height = 0.0f) {
  ImGui::SameLine();
  const float lineHeight = (height > 0.0f) ? height : ImGui::GetFrameHeight();
  const ImVec2 pos = ImGui::GetCursorScreenPos();
  const ImU32 col = ImGui::GetColorU32(ImGuiCol_Separator);
  ImGui::GetWindowDrawList()->AddLine(
      ImVec2(pos.x + 2.0f, pos.y + 2.0f),
      ImVec2(pos.x + 2.0f, pos.y + lineHeight - 2.0f),
      col,
      1.0f);
  ImGui::Dummy(ImVec2(5.0f, lineHeight));
}

// Renders a compact rounded status pill with background tint and text.
inline void statusPill(const char* text, const ImVec4& bgColor, const ImVec4& textColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f)) {
  const ImVec2 textSize = ImGui::CalcTextSize(text);
  const float padX = 8.0f;
  const float padY = 2.0f;
  const ImVec2 pillSize(textSize.x + padX * 2.0f, textSize.y + padY * 2.0f);
  const ImVec2 pos = ImGui::GetCursorScreenPos();
  ImDrawList* drawList = ImGui::GetWindowDrawList();
  drawList->AddRectFilled(
      pos,
      ImVec2(pos.x + pillSize.x, pos.y + pillSize.y),
      ImGui::ColorConvertFloat4ToU32(bgColor),
      pillSize.y * 0.5f);
  drawList->AddText(
      ImVec2(pos.x + padX, pos.y + padY),
      ImGui::ColorConvertFloat4ToU32(textColor),
      text);
  ImGui::Dummy(pillSize);
}

} // namespace openmat::ide
