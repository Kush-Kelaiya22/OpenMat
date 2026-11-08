#include "editor.hpp"
#include <fstream>
#include <sstream>

namespace openmat::ide {

namespace {

TextEditor::Palette createMatlabDarkPalette() {
  TextEditor::Palette p;
  // Authentic MATLAB Desktop Dark Theme Colors
  p[(size_t)TextEditor::PaletteIndex::Default]                 = IM_COL32(220, 220, 220, 255); // Clean off-white
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = IM_COL32(74, 164, 255, 255);  // MATLAB Dark Blue (#4AA4FF)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = IM_COL32(181, 206, 168, 255); // Sage Green (#B5CEA8)
  p[(size_t)TextEditor::PaletteIndex::String]                  = IM_COL32(206, 145, 120, 255); // Warm Rose-Brown (#CE9178)
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = IM_COL32(206, 145, 120, 255);
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = IM_COL32(212, 212, 212, 255); // Crisp slate-gray
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = IM_COL32(197, 134, 192, 255); // Soft Violet (#C586C0)
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = IM_COL32(220, 220, 220, 255); // Standard text
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = IM_COL32(156, 220, 254, 255); // Light Cyan (#9CDCFE)
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = IM_COL32(197, 134, 192, 255);
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = IM_COL32(106, 153, 85, 255);  // Muted Olive Green (#6A9955)
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = IM_COL32(106, 153, 85, 255);
  p[(size_t)TextEditor::PaletteIndex::Background]              = IM_COL32(30, 32, 36, 255);    // MATLAB Slate Dark (#1E2024)
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = IM_COL32(255, 255, 255, 255); // White
  p[(size_t)TextEditor::PaletteIndex::Selection]               = IM_COL32(38, 79, 120, 160);   // Deep Blue (#264F78)
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = IM_COL32(244, 71, 71, 200);   // Red
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = IM_COL32(230, 60, 60, 240);   // Breakpoint
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = IM_COL32(133, 133, 133, 255); // Muted gray line numbers
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = IM_COL32(255, 255, 255, 12);  // Subtle row highlight
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = IM_COL32(255, 255, 255, 6);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = IM_COL32(255, 255, 255, 24);
  return p;
}

TextEditor::Palette createMatlabLightPalette() {
  TextEditor::Palette p;
  // Authentic MATLAB Classic / Modern Light Theme Colors
  p[(size_t)TextEditor::PaletteIndex::Default]                 = IM_COL32(17, 17, 17, 255);     // Near-black charcoal
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = IM_COL32(0, 0, 255, 255);      // Pure MATLAB Blue (#0000FF)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = IM_COL32(17, 17, 17, 255);     // Charcoal
  p[(size_t)TextEditor::PaletteIndex::String]                  = IM_COL32(160, 32, 240, 255);   // Pure MATLAB Purple (#A020F0)
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = IM_COL32(160, 32, 240, 255);   // Purple
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = IM_COL32(30, 30, 30, 255);     // Deep charcoal
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = IM_COL32(160, 32, 240, 255);   // Purple
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = IM_COL32(17, 17, 17, 255);     // Charcoal
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = IM_COL32(0, 80, 128, 255);     // Subtle deep cyan-blue built-ins
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = IM_COL32(160, 32, 240, 255);
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = IM_COL32(34, 139, 34, 255);    // Classic Forest Green (#228B22)
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = IM_COL32(34, 139, 34, 255);    // Forest Green
  p[(size_t)TextEditor::PaletteIndex::Background]              = IM_COL32(255, 255, 255, 255); // Pure white canvas
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = IM_COL32(0, 0, 0, 255);       // Pure black
  p[(size_t)TextEditor::PaletteIndex::Selection]               = IM_COL32(180, 213, 254, 150); // Soft sky blue selection
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = IM_COL32(220, 20, 20, 200);
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = IM_COL32(220, 40, 40, 240);
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = IM_COL32(128, 128, 128, 255); // Standard grey line numbers
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = IM_COL32(235, 242, 252, 120); // Soft light blue highlight
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = IM_COL32(245, 245, 245, 80);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = IM_COL32(200, 220, 245, 255);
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
      "plot", "plot3", "surf", "mesh", "peaks", "hold", "grid", "xlabel", "ylabel", "zlabel",
      "title", "legend", "xlim", "ylim", "zlim", "colormap", "colorbar", "figure", "clf", "close",
      // System & Hardware
      "disp", "whos", "who", "clear", "clc", "format", "help",
      "gpuArray", "gather", "gpuDevice", "tic", "toc", "load", "save",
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
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
}

void CodeEditor::newFile(const std::string& path) {
  editor_.SetText("");
  filePath_ = path.empty() ? "untitled.m" : path;
  hasFileOpen_ = true;
  isModified_ = false;
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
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

bool CodeEditor::saveToFile(const std::string& path) {
  std::string target = path.empty() ? filePath_ : path;
  if (target.empty()) target = "untitled.m";
  std::ofstream f(target);
  if (!f.is_open()) return false;
  f << editor_.GetText();
  filePath_ = target;
  hasFileOpen_ = true;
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
  isModified_ = false;
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
  return true;
}

void CodeEditor::render(const char* title, bool* p_open) {
  if (hasFileOpen_ && editor_.IsTextChanged()) {
    isModified_ = true;
  }

  (void)title;
  std::string windowTitle = hasFileOpen_
      ? ("Editor: " + filePath_ + (isModified_ ? " *###OpenMatEditor" : "###OpenMatEditor"))
      : "Editor###OpenMatEditor";

  ImGui::Begin(windowTitle.c_str(), p_open);

  auto responsiveSameLine = [](float nextItemWidth) {
    if (ImGui::GetContentRegionAvail().x >= nextItemWidth + ImGui::GetStyle().ItemSpacing.x + 4.0f) {
      ImGui::SameLine();
    }
  };

  // Status and quick action toolbar with responsive wrapping
  if (hasFileOpen_) {
    if (ImGui::Button("Run (F5)")) {
      requestRun = true;
    }
    responsiveSameLine(80.0f);
    if (ImGui::Button("Eval (F9)")) {
      requestEval = true;
    }
    responsiveSameLine(90.0f);
  }

  if (ImGui::Button("New (Ctrl+N)")) {
    requestNew = true;
  }
  responsiveSameLine(95.0f);
  if (ImGui::Button("Open (Ctrl+O)")) {
    requestOpen = true;
  }

  if (hasFileOpen_) {
    responsiveSameLine(90.0f);
    if (ImGui::Button("Save (Ctrl+S)")) {
      requestSave = true;
    }
    responsiveSameLine(85.0f);
    if (ImGui::Button("Save As...")) {
      requestSaveAs = true;
    }
    responsiveSameLine(95.0f);
    if (ImGui::Button("Close (Ctrl+W)")) {
      requestClose = true;
    }
    responsiveSameLine(120.0f);
    if (ImGui::Button("Breakpoint (F12)")) {
      toggleBreakpointAtCursor();
    }
    if (ImGui::GetContentRegionAvail().x > 180.0f) {
      ImGui::SameLine();
      ImGui::TextDisabled("| Ln %d, Col %d | %d lines", getCursorLine(), getCursorColumn(), editor_.GetTotalLines());
    }
  }

  ImGui::Separator();

  ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x < 50.0f) avail.x = 50.0f;
  if (avail.y < 50.0f) avail.y = 50.0f;

  if (hasFileOpen_) {
    // Render real-time syntax-highlighted editor taking full remaining available space
    editor_.Render("CodeEditorArea", avail);
  } else {
    // Clean, professional MATLAB-like empty state (no unsaved file open by default)
    float blockHeight = 110.0f;
    float startY = ImGui::GetCursorPosY() + std::max((avail.y - blockHeight) * 0.35f, 20.0f);
    ImGui::SetCursorPosY(startY);

    const char* line1 = "No file currently open.";
    float w1 = ImGui::CalcTextSize(line1).x;
    ImGui::SetCursorPosX((avail.x - w1) * 0.5f);
    ImGui::TextDisabled("%s", line1);

    const char* line2 = "Click a script (.m) in Current Folder, or create a new file to begin editing.";
    float w2 = ImGui::CalcTextSize(line2).x;
    ImGui::SetCursorPosX((avail.x - w2) * 0.5f);
    ImGui::TextDisabled("%s", line2);

    ImGui::Spacing();
    ImGui::Spacing();

    float btnW = 120.0f;
    float totalBtnW = btnW * 2 + ImGui::GetStyle().ItemSpacing.x;
    ImGui::SetCursorPosX((avail.x - totalBtnW) * 0.5f);
    if (ImGui::Button("New Script", ImVec2(btnW, 0))) {
      requestNew = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Open File...", ImVec2(btnW, 0))) {
      requestOpen = true;
    }
  }

  ImGui::End();
}

} // namespace openmat::ide
