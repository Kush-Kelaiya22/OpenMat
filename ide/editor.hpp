#pragma once
#include <string>
#include <unordered_set>
#include "TextEditor.h"

namespace openmat::ide {

class CodeEditor {
public:
  CodeEditor();

  void setText(const std::string& text);
  std::string getText() const;
  void clear();
  void newFile(const std::string& path = "untitled.m");

  void render(const char* title, bool* p_open = nullptr);

  void setDarkMode(bool dark);
  void setShowLineNumbers(bool show);

  // File state
  bool hasFileOpen() const { return hasFileOpen_; }

  // Selection & text inspection for function keys (F9, etc.)
  bool hasSelection() const { return editor_.HasSelection(); }
  std::string getSelectedText() const { return editor_.GetSelectedText(); }
  std::string getCurrentLineText() const { return editor_.GetCurrentLineText(); }
  int getCursorLine() const { return editor_.GetCursorPosition().mLine + 1; }
  int getCursorColumn() const { return editor_.GetCursorPosition().mColumn + 1; }

  // Standard editor action shortcuts
  void selectAll() { editor_.SelectAll(); }
  void copy() { editor_.Copy(); }
  void cut() { editor_.Cut(); }
  void paste() { editor_.Paste(); }
  bool canUndo() const { return hasFileOpen_ && editor_.CanUndo(); }
  bool canRedo() const { return hasFileOpen_ && editor_.CanRedo(); }
  void undo();
  void redo();
  void updateModifiedStatus();

  // Breakpoints (F12)
  void toggleBreakpointAtCursor();
  const std::unordered_set<int>& getBreakpoints() const { return breakpoints_; }

  // File loading and saving (Ctrl+S, Ctrl+O)
  bool saveToFile(const std::string& path = "", bool force = false);
  bool loadFromFile(const std::string& path);
  const std::string& getFilePath() const { return filePath_; }
  void setFilePath(const std::string& path) { filePath_ = path; }
  bool isModified() const { return hasFileOpen_ && (isModified_ || editor_.GetUndoIndex() != savedUndoIndex_); }
  bool isUntitled() const { return filePath_ == "untitled.m" || filePath_.empty(); }

  bool showLineNumbers = true;
  bool highlightCurrentLine = true;
  int tabWidth = 4;

  // Action requests from Editor toolbar
  bool requestRun = false;
  bool requestEval = false;
  bool requestNew = false;
  bool requestOpen = false;
  bool requestSave = false;
  bool requestSaveAs = false;
  bool requestClose = false;

private:
  TextEditor editor_;
  bool isDark_ = true;
  bool isModified_ = false;
  int savedUndoIndex_ = 0;
  bool hasFileOpen_ = false;
  std::string filePath_ = "";
  std::unordered_set<int> breakpoints_;
};

} // namespace openmat::ide
