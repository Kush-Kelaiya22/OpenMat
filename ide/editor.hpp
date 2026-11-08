#pragma once
#include <string>
#include <vector>
#include "imgui.h"

namespace openmat::ide {

enum class TokenType {
  Normal,
  Keyword,
  Builtin,
  Number,
  String,
  Comment,
  Operator
};

struct Token {
  TokenType type;
  size_t start;
  size_t length;
};

class CodeEditor {
public:
  CodeEditor();

  void setText(const std::string& text);
  std::string getText() const;
  void clear();

  void render(const char* title, bool* p_open = nullptr);

  bool isDirty() const { return dirty_; }
  void markClean() { dirty_ = false; }

  // Font and display preferences
  bool showLineNumbers = true;
  bool highlightCurrentLine = true;
  int tabWidth = 4;

private:
  void tokenizeLine(const std::string& line, std::vector<Token>& tokens) const;

  std::vector<std::string> lines_;
  int cursorLine_ = 0;
  int cursorCol_ = 0;
  bool dirty_ = false;
  char lineBuffer_[4096] = {};
};

} // namespace openmat::ide
