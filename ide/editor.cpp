#include "editor.hpp"
#include <fstream>
#include <sstream>

namespace openmat::ide {

namespace {

TextEditor::Palette createMatlabDarkPalette() {
  TextEditor::Palette p;
  p[(size_t)TextEditor::PaletteIndex::Default]                 = 0xFFE0E0E0; // Bright crisp text (#E0E0E0)
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = 0xFFD69C56; // MATLAB Blue (#569CD6)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = 0xFFB5CEA8; // Sage Green (#B5CEA8)
  p[(size_t)TextEditor::PaletteIndex::String]                  = 0xFFCE9178; // Warm Amber Coral (#CE9178)
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = 0xFFD7BA7D; // Golden Amber (#D7BA7D)
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = 0xFFD4D4D4; // Clean silver gray (#D4D4D4)
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = 0xFF9CDCFE; // Light blue
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = 0xFFE0E0E0; // Variable names
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = 0xFF4EC9B0; // Built-in functions Cyan/Teal (#4EC9B0)
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = 0xFFC586C0; // Magenta / Purple
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = 0xFF6A9955; // Vibrant Forest Green (#6A9955)
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = 0xFF6A9955; // Vibrant Forest Green (#6A9955)
  p[(size_t)TextEditor::PaletteIndex::Background]              = 0xFF1E1E1E; // Match IDE dark (#1E1E1E)
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = 0xFFFFFFFF; // Pure white cursor
  p[(size_t)TextEditor::PaletteIndex::Selection]               = 0x60264F78; // Translucent VS Blue selection
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = 0x800020FF; // Red error highlight
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = 0x80F08000; // Orange breakpoint
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = 0xFF858585; // Clean gray line numbers
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = 0x20FFFFFF; // Subtle line highlight
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = 0x10FFFFFF;
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = 0x30FFFFFF;
  return p;
}

TextEditor::Palette createMatlabLightPalette() {
  TextEditor::Palette p;
  p[(size_t)TextEditor::PaletteIndex::Default]                 = 0xFF1A1A1A; // Dark charcoal text
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = 0xFFB00000; // MATLAB dark blue/red
  p[(size_t)TextEditor::PaletteIndex::Number]                  = 0xFF006600; // Deep green
  p[(size_t)TextEditor::PaletteIndex::String]                  = 0xFF8820A0; // Purple/magenta string
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = 0xFF8820A0;
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = 0xFF222222;
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = 0xFF005080;
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = 0xFF1A1A1A;
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = 0xFF0050A0; // Blue builtins
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = 0xFFA02080;
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = 0xFF227722; // Green comment
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = 0xFF227722;
  p[(size_t)TextEditor::PaletteIndex::Background]              = 0xFFFCFCFC; // Clean white
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = 0xFF000000;
  p[(size_t)TextEditor::PaletteIndex::Selection]               = 0x60A0C0E0;
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = 0x800000FF;
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = 0x80F08000;
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = 0xFF888888;
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = 0x10000000;
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = 0x08000000;
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = 0x20000000;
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
      "[\\[\\]\\{\\}\\!\\%\\^\\&\\*\\(\\)\\-\\+\\=\\~\\|\\<\\>\\?\\/\\;\\,\\.\\:\\'\\@]", TextEditor::PaletteIndex::Punctuation));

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
  filePath_ = "untitled.m";
}

void CodeEditor::setText(const std::string& text) {
  editor_.SetText(text);
  isModified_ = false;
}

std::string CodeEditor::getText() const {
  return editor_.GetText();
}

void CodeEditor::clear() {
  editor_.SetText("");
  filePath_ = "untitled.m";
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
  if (target.empty()) target = "script.m";
  std::ofstream f(target);
  if (!f.is_open()) return false;
  f << editor_.GetText();
  filePath_ = target;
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
  isModified_ = false;
  breakpoints_.clear();
  editor_.SetBreakpoints(breakpoints_);
  return true;
}

void CodeEditor::render(const char* title, bool* p_open) {
  if (editor_.IsTextChanged()) {
    isModified_ = true;
  }

  (void)title;
  std::string windowTitle = "Editor: " + filePath_ + (isModified_ ? " *###OpenMatEditor" : "###OpenMatEditor");
  ImGui::Begin(windowTitle.c_str(), p_open);

  auto responsiveSameLine = [](float nextItemWidth) {
    if (ImGui::GetContentRegionAvail().x >= nextItemWidth + ImGui::GetStyle().ItemSpacing.x + 4.0f) {
      ImGui::SameLine();
    }
  };

  // Status and quick action toolbar with responsive wrapping
  if (ImGui::Button("Run (F5)")) {
    requestRun = true;
  }
  responsiveSameLine(80.0f);
  if (ImGui::Button("Eval (F9)")) {
    requestEval = true;
  }
  responsiveSameLine(90.0f);
  if (ImGui::Button("New (Ctrl+N)")) {
    requestNew = true;
  }
  responsiveSameLine(95.0f);
  if (ImGui::Button("Open (Ctrl+O)")) {
    requestOpen = true;
  }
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

  ImGui::Separator();

  // Render real-time syntax-highlighted editor taking full remaining available space
  ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x < 50.0f) avail.x = 50.0f;
  if (avail.y < 50.0f) avail.y = 50.0f;
  editor_.Render("CodeEditorArea", avail);

  ImGui::End();
}

} // namespace openmat::ide
