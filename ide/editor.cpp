#include "editor.hpp"
#include "ui_helpers.hpp"
#include "openmat/session.hpp"
#include <fstream>
#include <sstream>
#include <cctype>

namespace openmat::ide {

namespace {

TextEditor::Palette createMatlabDarkPalette() {
  TextEditor::Palette p;
  // Authentic MATLAB Desktop Dark Theme Colors
  p[(size_t)TextEditor::PaletteIndex::Default]                 = IM_COL32(230, 237, 243, 255); // Crisp off-white (#E6EDF3)
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = IM_COL32(88, 166, 255, 255);  // Electric Sky-Cobalt (#58A6FF)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = IM_COL32(255, 171, 112, 255); // Radiant Warm Amber (#FFAB70)
  p[(size_t)TextEditor::PaletteIndex::String]                  = IM_COL32(255, 123, 114, 255); // Radiant Coral Rose (#FF7B72)
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = IM_COL32(255, 123, 114, 255);
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = IM_COL32(201, 209, 217, 255); // Bright slate (#C9D1D9)
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = IM_COL32(210, 168, 255, 255); // Light Orchid (#D2A8FF)
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = IM_COL32(230, 237, 243, 255); // Clean text
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = IM_COL32(86, 212, 221, 255);  // Crystal Teal Built-ins (#56D4DD)
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = IM_COL32(210, 168, 255, 255);
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = IM_COL32(126, 231, 135, 255); // Vibrant Mint Green (#7EE787)
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = IM_COL32(126, 231, 135, 255);
  p[(size_t)TextEditor::PaletteIndex::Background]              = IM_COL32(24, 28, 36, 255);    // Deep modern MATLAB dark (#181C24)
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = IM_COL32(255, 255, 255, 255); // Pure white
  p[(size_t)TextEditor::PaletteIndex::Selection]               = IM_COL32(41, 98, 178, 160);   // Sapphire selection
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = IM_COL32(248, 81, 73, 200);   // Coral red
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = IM_COL32(248, 81, 73, 240);   // Breakpoint
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = IM_COL32(139, 148, 158, 255); // Muted slate line numbers
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = IM_COL32(255, 255, 255, 14);  // Subtle row highlight
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = IM_COL32(255, 255, 255, 8);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = IM_COL32(255, 255, 255, 30);
  return p;
}

TextEditor::Palette createMatlabLightPalette() {
  TextEditor::Palette p;
  // Authentic MATLAB Classic & Modern Light Theme Colors
  p[(size_t)TextEditor::PaletteIndex::Default]                 = IM_COL32(36, 41, 47, 255);     // Dark charcoal text (#24292F)
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = IM_COL32(0, 80, 179, 255);     // Official MATLAB Royal Blue (#0050B3)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = IM_COL32(149, 56, 0, 255);     // Warm Terracotta / Amber (#953800)
  p[(size_t)TextEditor::PaletteIndex::String]                  = IM_COL32(126, 47, 142, 255);   // Official MATLAB Purple (#7E2F8E)
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = IM_COL32(126, 47, 142, 255);   // Purple
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = IM_COL32(40, 40, 40, 255);     // Neutral punctuation
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = IM_COL32(126, 47, 142, 255);   // Purple
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = IM_COL32(36, 41, 47, 255);     // Charcoal
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = IM_COL32(0, 111, 138, 255);    // Deep Cyan/Teal built-ins (#006F8A)
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = IM_COL32(126, 47, 142, 255);
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = IM_COL32(26, 127, 55, 255);    // Emerald Forest Green (#1A7F37)
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = IM_COL32(26, 127, 55, 255);    // Forest Green
  p[(size_t)TextEditor::PaletteIndex::Background]              = IM_COL32(255, 255, 255, 255);  // Pure white canvas
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = IM_COL32(0, 0, 0, 255);        // Black
  p[(size_t)TextEditor::PaletteIndex::Selection]               = IM_COL32(182, 218, 254, 160);  // Soft sky blue selection
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = IM_COL32(207, 34, 46, 200);
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = IM_COL32(207, 34, 46, 240);
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = IM_COL32(110, 119, 129, 255);  // Slate line numbers
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = IM_COL32(235, 242, 252, 130);  // Soft light blue highlight
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = IM_COL32(245, 245, 245, 80);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = IM_COL32(195, 215, 240, 255);
  return p;
}

TextEditor::LanguageDefinition createMatlabDefinition() {
  TextEditor::LanguageDefinition lang;

  static const char* const keywords[] = {
      "function", "end", "if", "else", "elseif", "for", "while",
      "break", "continue", "return", "switch", "case", "otherwise",
      "try", "catch", "global", "persistent", "classdef", "properties",
      "methods", "events", "arguments", "spmd", "parfor"};

  for (auto& k : keywords) {
    lang.mKeywords.insert(k);
  }

  static const char* const builtins[] = {
      // Trigonometric & Elementary Math
      "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sinh", "cosh", "tanh",
      "exp", "log", "log2", "log10", "sqrt", "abs", "round", "floor", "ceil", "mod", "rem",
      // Linear Algebra
      "inv", "det", "rank", "eig", "svd", "lu", "qr", "chol", "norm", "dot", "cross",
      "rot2d", "rotx", "roty", "rotz",
      // Constructors & Generators
      "zeros", "ones", "eye", "rand", "randn", "linspace", "logspace", "colon",
      "reshape", "repmat", "diag", "size", "length", "numel", "ndims",
      // Statistics
      "sum", "mean", "median", "std", "var", "min", "max", "all", "any", "find", "sort",
      // Plotting & Graphics
      "plot", "plot3", "fplot", "fsurf", "surf", "mesh", "peaks", "hold", "grid", "axis",
      "xlabel", "ylabel", "zlabel", "title", "legend", "xlim", "ylim", "zlim", "colormap", "colorbar", "figure", "clf", "close",
      // System & Hardware
      "disp", "whos", "who", "clear", "clc", "format", "help", "equations",
      "gpuArray", "gather", "gpuDevice", "tic", "toc", "load", "save", "run",
      // Constants
      "pi", "eps", "Inf", "NaN", "i", "j", "true", "false", "ans"};

  for (auto& b : builtins) {
    TextEditor::Identifier id;
    id.mDeclaration = "Built-in MATLAB function";
    lang.mIdentifiers.insert(std::make_pair(std::string(b), id));
  }

  // Token Regexes
  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "\"(\\\\.|[^\"])*\"", TextEditor::PaletteIndex::String));
  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "'(\\\\.|[^'])*'", TextEditor::PaletteIndex::String));

  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "0[xX][0-9a-fA-F]+", TextEditor::PaletteIndex::Number));
  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "[+-]?([0-9]+([.][0-9]*)?|[.][0-9]+)([eE][+-]?[0-9]+)?", TextEditor::PaletteIndex::Number));
  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "[+-]?[0-9]+", TextEditor::PaletteIndex::Number));

  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "[a-zA-Z_][a-zA-Z0-9_]*", TextEditor::PaletteIndex::Identifier));

  lang.mTokenRegexStrings.push_back(std::make_pair<std::string, TextEditor::PaletteIndex>(
      "[\\[\\]\\{\\}\\!\\^\\&\\*\\(\\)\\-\\+\\=\\~\\|\\<\\>\\?\\/\\;\\,\\.\\:\\@]", TextEditor::PaletteIndex::Punctuation));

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
  editor_.SetPalette(createMatlabDarkPalette());
  editor_.SetShowWhitespaces(false);
  editor_.SetText("");
  isDark_ = true;
  isModified_ = false;
  hasFileOpen_ = false;
  filePath_ = "";
}

void CodeEditor::setText(const std::string& text) {
  editor_.SetText(text);
  hasFileOpen_ = true;
  isModified_ = false;
}

std::string CodeEditor::getText() const {
  if (!hasFileOpen_) return "";
  return editor_.GetText();
}

void CodeEditor::clear() {
  editor_.SetText("");
  filePath_ = "";
  hasFileOpen_ = false;
  isModified_ = false;
  savedUndoIndex_ = 0;
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
}

void CodeEditor::newFile(const std::string& path) {
  editor_.SetText("");
  filePath_ = path.empty() ? "untitled.m" : path;
  hasFileOpen_ = true;
  isModified_ = false;
  savedUndoIndex_ = 0;
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
}

void CodeEditor::updateModifiedStatus() {
  if (!hasFileOpen_) {
    isModified_ = false;
    return;
  }
  isModified_ = (editor_.GetUndoIndex() != savedUndoIndex_);
}

void CodeEditor::undo() {
  if (canUndo()) {
    editor_.Undo();
    updateModifiedStatus();
  }
}

void CodeEditor::redo() {
  if (canRedo()) {
    editor_.Redo();
    updateModifiedStatus();
  }
}

void CodeEditor::setDarkMode(bool dark) {
  isDark_ = dark;
  editor_.SetPalette(dark ? createMatlabDarkPalette() : createMatlabLightPalette());
}

void CodeEditor::setShowLineNumbers(bool show) {
  showLineNumbers = show;
}

void CodeEditor::toggleBreakpointAtCursor() {
  if (!hasFileOpen_) return;
  int line = getCursorLine();
  if (breakpoints_.count(line)) {
    breakpoints_.erase(line);
  } else {
    breakpoints_.insert(line);
  }
  editor_.SetBreakpoints(breakpoints_);
}

bool CodeEditor::saveToFile(const std::string& path, bool force) {
  std::string target = path.empty() ? filePath_ : path;
  if (target.empty()) target = "untitled.m";

  // Requirement: Save only when there is modification! If no modification and not forced, skip writing to disk.
  if (path.empty() && !isModified_ && !force && target != "untitled.m") {
    return true; // Already up-to-date, avoid redundant disk write
  }

  std::ofstream f(target);
  if (!f.is_open()) return false;
  f << editor_.GetText();
  filePath_ = target;
  hasFileOpen_ = true;
  savedUndoIndex_ = editor_.GetUndoIndex();
  isModified_ = false;
  return true;
}

bool CodeEditor::loadFromFile(const std::string& path) {
  std::ifstream f(path);
  if (!f.is_open()) return false;
  std::stringstream buf;
  buf << f.rdbuf();
  editor_.SetText(buf.str());
  filePath_ = path;
  hasFileOpen_ = true;
  savedUndoIndex_ = editor_.GetUndoIndex();
  isModified_ = false;
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
  return true;
}

void CodeEditor::render(const char* title, bool* p_open) {
  if (hasFileOpen_ && editor_.IsTextChanged()) {
    updateModifiedStatus();
  }

  (void)title;
  std::string windowTitle = hasFileOpen_
      ? ("Editor: " + filePath_ + (isModified_ ? " *###OpenMatEditor" : "###OpenMatEditor"))
      : "Editor###OpenMatEditor";

  ImGui::Begin(windowTitle.c_str(), p_open);

  // Compact non-overlapping toolbar
  if (hasFileOpen_) {
    if (toolbarButton("Run (F5)", true)) {
      requestRun = true;
    }
    if (toolbarButton("Eval (F9)")) {
      requestEval = true;
    }
  }

  if (toolbarButton("New (Ctrl+N)", !hasFileOpen_)) {
    requestNew = true;
  }
  if (toolbarButton("Open (Ctrl+O)")) {
    requestOpen = true;
  }

  if (hasFileOpen_) {
    if (toolbarButton("Save (Ctrl+S)")) {
      requestSave = true;
    }
    if (toolbarButton("Save As...")) {
      requestSaveAs = true;
    }
    wrapSameLine(calcButtonWidth("Undo"));
    if (!canUndo()) ImGui::BeginDisabled();
    if (ImGui::Button("Undo")) {
      undo();
    }
    if (!canUndo()) ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
      ImGui::SetTooltip("Undo last edit (Ctrl+Z)");
    }
    wrapSameLine(calcButtonWidth("Redo"));
    if (!canRedo()) ImGui::BeginDisabled();
    if (ImGui::Button("Redo")) {
      redo();
    }
    if (!canRedo()) ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
      ImGui::SetTooltip("Redo last edit (Ctrl+Y)");
    }
    if (toolbarButton("Close (Ctrl+W)")) {
      requestClose = true;
    }
    if (toolbarButton("Breakpoint (F12)")) {
      toggleBreakpointAtCursor();
    }
  }

  // Clean breadcrumb & status strip when a file is open
  if (hasFileOpen_) {
    ImGui::Separator();
    ImGui::TextDisabled("%s%s", filePath_.c_str(), isModified_ ? " *" : "");
    char statusBuf[64];
    std::snprintf(statusBuf, sizeof(statusBuf), "Ln %d, Col %d  |  %d lines",
                  getCursorLine(), getCursorColumn(), editor_.GetTotalLines());
    float statusW = ImGui::CalcTextSize(statusBuf).x + 8.0f;
    float rightEdge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + statusW <= rightEdge) {
      ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - statusW + 4.0f);
      ImGui::TextDisabled("%s", statusBuf);
    }
  }

  ImGui::Separator();

  ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x < 50.0f) avail.x = 50.0f;
  if (avail.y < 50.0f) avail.y = 50.0f;

  if (hasFileOpen_) {
    // Render real-time syntax-highlighted editor taking full remaining available space
    ImVec2 edMin = ImGui::GetCursorScreenPos();
    editor_.Render("CodeEditorArea", avail);

    // VS Code-style rich function hover tooltip
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
      ImVec2 mp = ImGui::GetMousePos();
      float lineH = ImGui::GetFontSize() + 2.0f;
      float charW = ImGui::CalcTextSize("M").x;
      float gutterW = showLineNumbers ? (charW * 5.0f + 16.0f) : 12.0f;
      int hoverLine = static_cast<int>((mp.y - edMin.y) / std::max(1.0f, lineH));
      int hoverCol = static_cast<int>((mp.x - edMin.x - gutterW) / std::max(1.0f, charW));

      auto lines = editor_.GetTextLines();
      if (hoverLine >= 0 && hoverLine < static_cast<int>(lines.size()) && hoverCol >= 0) {
        const std::string& ln = lines[hoverLine];
        if (hoverCol < static_cast<int>(ln.size())) {
          auto isIdChar = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
          if (isIdChar(ln[hoverCol])) {
            int start = hoverCol;
            while (start > 0 && isIdChar(ln[start - 1])) start--;
            int end = hoverCol;
            while (end + 1 < static_cast<int>(ln.size()) && isIdChar(ln[end + 1])) end++;
            std::string word = ln.substr(start, end - start + 1);

            openmat::HelpSummary info;
            if (openmat::Session::getFunctionHelp(word, info)) {
              ImGui::BeginTooltip();
              ImGui::PushTextWrapPos(430.0f);
              ImGui::TextColored(ImVec4(0.35f, 0.72f, 1.0f, 1.0f), "(function) %s", info.name.c_str());
              ImGui::SameLine();
              ImGui::TextDisabled("[%s]", info.category.c_str());
              if (!info.signature.empty()) {
                ImGui::TextColored(ImVec4(0.86f, 0.90f, 0.96f, 1.0f), "%s", info.signature.c_str());
              }
              ImGui::Separator();
              ImGui::TextWrapped("%s", info.brief.c_str());
              if (!info.params.empty()) {
                ImGui::Spacing();
                ImGui::TextDisabled("Parameters:");
                for (const auto& p : info.params) {
                  if (!p.defaultVal.empty()) {
                    ImGui::BulletText("%s (%s = %s): %s", p.name.c_str(), p.type.c_str(), p.defaultVal.c_str(), p.desc.c_str());
                  } else {
                    ImGui::BulletText("%s (%s): %s", p.name.c_str(), p.type.c_str(), p.desc.c_str());
                  }
                }
              }
              if (!info.example.empty()) {
                ImGui::Spacing();
                ImGui::TextDisabled("Example: %s", info.example.c_str());
              }
              ImGui::PopTextWrapPos();
              ImGui::EndTooltip();
            }
          }
        }
      }
    }
  } else {
    // Refined empty-state welcome card
    const float cardW = std::min(avail.x - 32.0f, 460.0f);
    const float cardH = 148.0f;
    if (cardW > 120.0f && avail.y > cardH + 20.0f) {
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail.x - cardW) * 0.5f);
      ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (avail.y - cardH) * 0.38f);
      ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 18.0f));
      if (ImGui::BeginChild("EditorWelcomeCard", ImVec2(cardW, cardH), true,
                            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        const char* titleTxt = "OpenMat Editor";
        float tw = ImGui::CalcTextSize(titleTxt).x;
        ImGui::SetCursorPosX((cardW - tw) * 0.5f);
        ImGui::TextUnformatted(titleTxt);

        ImGui::Spacing();
        const char* subTxt = "Select a .m script in Current Folder or start a new file.";
        float sw = ImGui::CalcTextSize(subTxt).x;
        ImGui::SetCursorPosX(std::max((cardW - sw) * 0.5f, 12.0f));
        ImGui::TextDisabled("%s", subTxt);

        ImGui::Spacing();
        ImGui::Spacing();

        const float btnW = 124.0f;
        const float totalBtnW = btnW * 2.0f + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX((cardW - totalBtnW) * 0.5f);
        if (ImGui::Button("New Script", ImVec2(btnW, 0))) {
          requestNew = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Open File...", ImVec2(btnW, 0))) {
          requestOpen = true;
        }
      }
      ImGui::EndChild();
      ImGui::PopStyleVar(2);
    }
  }

  ImGui::End();
}

} // namespace openmat::ide
