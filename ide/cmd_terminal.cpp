#include "cmd_terminal.hpp"
#include "ui_helpers.hpp"
#include <algorithm>
#include <cstring>
#include "openmat/version.hpp"
#include "openmat/backend.hpp"

namespace openmat::ide {

CommandTerminal::CommandTerminal() {
  // Clean initialization without demo code
  lines_.push_back({"OpenMat " + std::string(version()) + " Interactive Command Window\n", false, false});
  lines_.push_back({backend::getDeviceDescription() + "\n", false, false});
  lines_.push_back({"Type commands at the prompt below. Use Up/Down arrows for history.\n\n", false, false});
}

void CommandTerminal::clear() {
  lines_.clear();
  lines_.shrink_to_fit();
}

void CommandTerminal::printOutput(const std::string& text, bool isError) {
  if (!text.empty()) {
    // Keep bounded history to minimize RAM footprint
    if (lines_.size() > 2000) {
      lines_.erase(lines_.begin(), lines_.begin() + 200);
    }
    lines_.push_back({text, isError, false});
    scrollToBottom_ = true;
  }
}

void CommandTerminal::printCommand(const std::string& cmd) {
  if (lines_.size() > 2000) {
    lines_.erase(lines_.begin(), lines_.begin() + 200);
  }
  lines_.push_back({">> " + cmd + "\n", false, true});
  if (history_.size() > 500) {
    history_.erase(history_.begin(), history_.begin() + 50);
  }
  history_.push_back(cmd);
  historyPos_ = -1;
  scrollToBottom_ = true;
}

int CommandTerminal::inputCallback(ImGuiInputTextCallbackData* data) {
  CommandTerminal* term = reinterpret_cast<CommandTerminal*>(data->UserData);
  if (!term || term->history_.empty()) return 0;

  if (data->EventKey == ImGuiKey_UpArrow) {
    if (term->historyPos_ == -1) {
      term->historyPos_ = static_cast<int>(term->history_.size()) - 1;
    } else if (term->historyPos_ > 0) {
      term->historyPos_--;
    }
    const std::string& prev = term->history_[term->historyPos_];
    data->DeleteChars(0, data->BufTextLen);
    data->InsertChars(0, prev.c_str());
  } else if (data->EventKey == ImGuiKey_DownArrow) {
    if (term->historyPos_ != -1) {
      if (term->historyPos_ + 1 < static_cast<int>(term->history_.size())) {
        term->historyPos_++;
        const std::string& next = term->history_[term->historyPos_];
        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, next.c_str());
      } else {
        term->historyPos_ = -1;
        data->DeleteChars(0, data->BufTextLen);
      }
    }
  }
  return 0;
}

void CommandTerminal::render(const char* title, const std::function<void(const std::string&)>& onExecute) {
  ImGui::Begin(title);

  // Clean header bar with non-overlapping hint
  ImGui::Checkbox("Word Wrap", &wordWrap);
  wrapSameLine(calcButtonWidth("Clear"));
  if (ImGui::SmallButton("Clear")) {
    clear();
  }
  const char* histHint = "Up/Down: History  |  clc: Clear";
  float hintW = ImGui::CalcTextSize(histHint).x + 8.0f;
  float rightEdge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
  if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + hintW <= rightEdge) {
    ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - hintW + 4.0f);
    ImGui::TextDisabled("%s", histHint);
  }

  ImGui::Separator();

  // Dynamically compute scroll area so footer input prompt never overlaps
  float footerHeight = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y + 4.0f;
  ImVec2 avail = ImGui::GetContentRegionAvail();
  float scrollHeight = avail.y - footerHeight;
  if (scrollHeight < 30.0f) scrollHeight = 30.0f;

  ImGuiWindowFlags childFlags = wordWrap ? 0 : ImGuiWindowFlags_HorizontalScrollbar;
  ImGui::BeginChild("TerminalScrollRegion", ImVec2(0, scrollHeight), false, childFlags);

  if (wordWrap) {
    ImGui::PushTextWrapPos(0.0f);
  }

  for (const auto& line : lines_) {
    if (line.isError) {
      ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(230, 50, 50, 255));
      ImGui::TextUnformatted(line.text.c_str());
      ImGui::PopStyleColor();
    } else if (line.isCommand) {
      ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(50, 150, 250, 255));
      ImGui::TextUnformatted(line.text.c_str());
      ImGui::PopStyleColor();
    } else {
      ImGui::TextUnformatted(line.text.c_str());
    }
  }

  if (wordWrap) {
    ImGui::PopTextWrapPos();
  }

  if (scrollToBottom_) {
    ImGui::SetScrollHereY(1.0f);
    scrollToBottom_ = false;
  }
  ImGui::EndChild();

  ImGui::Separator();

  // Command prompt fx >> with auto-scaling input box
  ImGui::AlignTextToFramePadding();
  ImGui::TextColored(ImVec4(0.1f, 0.5f, 0.9f, 1.0f), "fx >>");
  ImGui::SameLine();

  float inputWidth = ImGui::GetContentRegionAvail().x;
  if (inputWidth < 40.0f) inputWidth = 40.0f;
  ImGui::SetNextItemWidth(inputWidth);

  ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue |
                                  ImGuiInputTextFlags_CallbackHistory;

  if (reclaimFocus_) {
    ImGui::SetKeyboardFocusHere(-1);
    reclaimFocus_ = false;
  }

  if (ImGui::InputText("##TermInput", inputBuffer_, sizeof(inputBuffer_), inputFlags,
                       &CommandTerminal::inputCallback, this)) {
    std::string cmd = inputBuffer_;
    inputBuffer_[0] = '\0';
    if (!cmd.empty()) {
      printCommand(cmd);
      if (cmd == "clc") {
        clear();
      } else if (onExecute) {
        onExecute(cmd);
      }
    }
    reclaimFocus_ = true;
  }

  ImGui::End();
}

} // namespace openmat::ide
