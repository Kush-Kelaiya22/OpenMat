#pragma once
#include <string>
#include <vector>
#include <functional>
#include "imgui.h"

namespace openmat::ide {

struct TerminalLine {
  std::string text;
  bool isError = false;
  bool isCommand = false;
};

class CommandTerminal {
public:
  CommandTerminal();

  void printOutput(const std::string& text, bool isError = false);
  void printCommand(const std::string& cmd);
  void clear();

  // Render the interactive terminal window
  void render(const char* title, const std::function<void(const std::string&)>& onExecute);

  const std::vector<std::string>& history() const { return history_; }

  bool wordWrap = true; // Toggleable Word Wrap

private:
  std::vector<TerminalLine> lines_;
  std::vector<std::string> history_;
  int historyPos_ = -1;
  char inputBuffer_[2048] = {};
  bool scrollToBottom_ = false;
  bool reclaimFocus_ = false;

  static int inputCallback(ImGuiInputTextCallbackData* data);
};

} // namespace openmat::ide
