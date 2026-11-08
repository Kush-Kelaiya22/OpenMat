#include "editor.hpp"
#include <unordered_set>

namespace openmat::ide {

namespace {

TextEditor::LanguageDefinition createMatlabDefinition() {
  TextEditor::LanguageDefinition lang;

  static const char* const keywords[] = {
      "function", "end", "if", "else", "elseif", "for", "while",
      "break", "continue", "return", "switch", "case", "otherwise",
      "try", "catch", "global", "persistent", "classdef", "properties",
      "methods", "events"};

  for (auto& k : keywords) {
    lang.mKeywords.insert(k);
  }

  static const char* const builtins[] = {
      "sin", "cos", "tan", "asin", "acos", "atan", "exp", "log", "sqrt",
      "abs", "plot", "plot3", "surf", "mesh", "peaks", "zeros", "ones", "eye",
      "rand", "randn", "linspace", "inv", "det", "rank", "sum", "mean",
      "min", "max", "norm", "dot", "cross", "rot2d", "rotx", "roty", "rotz",
      "disp", "whos", "clear", "clc", "format", "help", "gpuArray", "gather", "gpuDevice"};

  for (auto& b : builtins) {
    TextEditor::Identifier id;
    id.mDeclaration = "Builtin function";
    lang.mIdentifiers.insert(std::make_pair(std::string(b), id));
  }

  lang.mSingleLineComment = "%";
  lang.mCommentStart = "%{";
  lang.mCommentEnd = "%}";

  lang.mCaseSensitive = true;
  lang.mAutoIndentation = true;
  lang.mName = "MATLAB";

  return lang;
}

} // namespace

CodeEditor::CodeEditor() {
  editor_.SetLanguageDefinition(createMatlabDefinition());
  editor_.SetPalette(TextEditor::GetLightPalette());
  editor_.SetShowWhitespaces(false);
  editor_.SetText(""); // Start completely clean without demo code
}

void CodeEditor::setText(const std::string& text) {
  editor_.SetText(text);
}

std::string CodeEditor::getText() const {
  return editor_.GetText();
}

void CodeEditor::clear() {
  editor_.SetText("");
}

void CodeEditor::setDarkMode(bool dark) {
  isDark_ = dark;
  editor_.SetPalette(dark ? TextEditor::GetDarkPalette() : TextEditor::GetLightPalette());
}

void CodeEditor::setShowLineNumbers(bool show) {
  showLineNumbers = show;
}

void CodeEditor::render(const char* title, bool* p_open) {
  ImGui::Begin(title, p_open);

  // Status and quick action toolbar
  if (ImGui::Button("Run (F5)")) {
    // caller handles F5 or execution
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear")) {
    clear();
  }
  ImGui::SameLine();
  auto cpos = editor_.GetCursorPosition();
  ImGui::TextDisabled("| Ln %d, Col %d | %d lines", cpos.mLine + 1, cpos.mColumn + 1, editor_.GetTotalLines());

  ImGui::Separator();

  // Render real-time syntax-highlighted editor directly as user types!
  editor_.Render("CodeEditorArea");

  ImGui::End();
}

} // namespace openmat::ide
