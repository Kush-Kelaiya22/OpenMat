#include "editor.hpp"
#include <fstream>
#include <sstream>

namespace openmat::ide {

namespace {

TextEditor::Palette createMatlabDarkPalette() {
  TextEditor::Palette p;
  p[(size_t)TextEditor::PaletteIndex::Default]                 = IM_COL32(235, 240, 248, 255); // Crisp bright silver-white
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = IM_COL32(86, 175, 255, 255);  // Electric Blue (#56AFFF)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = IM_COL32(255, 185, 75, 255);  // Radiant Amber Gold (#FFB94B)
  p[(size_t)TextEditor::PaletteIndex::String]                  = IM_COL32(255, 130, 115, 255); // Warm Peach Coral (#FF8273)
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = IM_COL32(255, 200, 130, 255); // Golden Sand
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = IM_COL32(195, 205, 220, 255); // Ice Platinum Gray
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = IM_COL32(215, 130, 255, 255); // Vibrant Orchid
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = IM_COL32(235, 240, 248, 255); // Clean bright text
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = IM_COL32(50, 230, 205, 255);  // Electric Mint Cyan (#32E6CD)
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = IM_COL32(215, 130, 255, 255); // Orchid
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = IM_COL32(115, 205, 105, 255); // Vibrant Leaf Green (#73CD69)
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = IM_COL32(115, 205, 105, 255); // Vibrant Leaf Green (#73CD69)
  p[(size_t)TextEditor::PaletteIndex::Background]              = IM_COL32(22, 24, 28, 255);    // Modern Slate Dark (#16181C)
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = IM_COL32(255, 255, 255, 255); // Pure white
  p[(size_t)TextEditor::PaletteIndex::Selection]               = IM_COL32(40, 100, 185, 150);  // Translucent Sapphire
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = IM_COL32(255, 60, 60, 190);   // Red
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = IM_COL32(255, 80, 30, 230);   // Vivid Orange-Red
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = IM_COL32(115, 128, 148, 255); // Clean Slate Gray
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = IM_COL32(255, 255, 255, 18);  // Subtle highlight
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = IM_COL32(255, 255, 255, 10);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = IM_COL32(255, 255, 255, 38);
  return p;
}

TextEditor::Palette createMatlabLightPalette() {
  TextEditor::Palette p;
  p[(size_t)TextEditor::PaletteIndex::Default]                 = IM_COL32(32, 38, 48, 255);    // Deep charcoal text
  p[(size_t)TextEditor::PaletteIndex::Keyword]                 = IM_COL32(0, 95, 225, 255);    // Vibrant Royal Blue (#005FE1)
  p[(size_t)TextEditor::PaletteIndex::Number]                  = IM_COL32(18, 135, 65, 255);   // Emerald Jade
  p[(size_t)TextEditor::PaletteIndex::String]                  = IM_COL32(200, 35, 35, 255);   // Rich Crimson
  p[(size_t)TextEditor::PaletteIndex::CharLiteral]             = IM_COL32(200, 35, 35, 255);
  p[(size_t)TextEditor::PaletteIndex::Punctuation]             = IM_COL32(45, 55, 70, 255);    // Deep slate
  p[(size_t)TextEditor::PaletteIndex::Preprocessor]            = IM_COL32(140, 45, 185, 255);  // Royal Violet
  p[(size_t)TextEditor::PaletteIndex::Identifier]              = IM_COL32(32, 38, 48, 255);
  p[(size_t)TextEditor::PaletteIndex::KnownIdentifier]         = IM_COL32(0, 115, 160, 255);   // Teal Cyan Built-in
  p[(size_t)TextEditor::PaletteIndex::PreprocIdentifier]       = IM_COL32(140, 45, 185, 255);
  p[(size_t)TextEditor::PaletteIndex::Comment]                 = IM_COL32(34, 140, 55, 255);   // Classic Forest Green
  p[(size_t)TextEditor::PaletteIndex::MultiLineComment]        = IM_COL32(34, 140, 55, 255);
  p[(size_t)TextEditor::PaletteIndex::Background]              = IM_COL32(255, 255, 255, 255); // Clean white
  p[(size_t)TextEditor::PaletteIndex::Cursor]                  = IM_COL32(0, 0, 0, 255);       // Pure black
  p[(size_t)TextEditor::PaletteIndex::Selection]               = IM_COL32(175, 215, 255, 140); // Soft sky blue
  p[(size_t)TextEditor::PaletteIndex::ErrorMarker]             = IM_COL32(255, 0, 0, 190);
  p[(size_t)TextEditor::PaletteIndex::Breakpoint]              = IM_COL32(230, 50, 30, 230);
  p[(size_t)TextEditor::PaletteIndex::LineNumber]              = IM_COL32(125, 135, 150, 255);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFill]         = IM_COL32(0, 0, 0, 12);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineFillInactive] = IM_COL32(0, 0, 0, 6);
  p[(size_t)TextEditor::PaletteIndex::CurrentLineEdge]         = IM_COL32(0, 0, 0, 25);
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
