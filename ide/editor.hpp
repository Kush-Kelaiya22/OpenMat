#pragma once
#include <string>
#include "TextEditor.h"

namespace openmat::ide {

class CodeEditor {
public:
  CodeEditor();

  void setText(const std::string& text);
  std::string getText() const;
  void clear();

  void render(const char* title, bool* p_open = nullptr);

  void setDarkMode(bool dark);
  void setShowLineNumbers(bool show);

  bool showLineNumbers = true;
  bool highlightCurrentLine = true;
  int tabWidth = 4;

private:
  TextEditor editor_;
  bool isDark_ = false;
};

} // namespace openmat::ide
