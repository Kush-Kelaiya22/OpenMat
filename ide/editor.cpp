#include "editor.hpp"
#include <cctype>
#include <algorithm>
#include <sstream>
#include <unordered_set>
#include "imgui_internal.h"

namespace openmat::ide {

namespace {

const std::unordered_set<std::string> KEYWORDS = {
    "function", "end", "if", "else", "elseif", "for", "while",
    "break", "continue", "return", "switch", "case", "otherwise",
    "try", "catch", "global", "persistent", "classdef", "properties",
    "methods", "events"};

const std::unordered_set<std::string> BUILTINS = {
    "sin", "cos", "tan", "asin", "acos", "atan", "exp", "log", "sqrt",
    "abs", "plot", "plot3", "surf", "mesh", "zeros", "ones", "eye",
    "rand", "randn", "linspace", "det", "inv", "rank", "sum", "mean",
    "min", "max", "disp", "whos", "who", "clear", "clc", "gpuArray",
    "gather", "gpuDevice", "peaks", "hold", "grid", "title", "xlabel", "ylabel"};

bool isIdentChar(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

} // namespace

CodeEditor::CodeEditor() {
  lines_.push_back(""); // Start clean, zero demo code
}

void CodeEditor::setText(const std::string& text) {
  lines_.clear();
  std::istringstream stream(text);
  std::string line;
  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    lines_.push_back(line);
  }
  if (lines_.empty()) lines_.push_back("");
  dirty_ = false;
}

std::string CodeEditor::getText() const {
  std::string result;
  for (size_t i = 0; i < lines_.size(); ++i) {
    result += lines_[i];
    if (i + 1 < lines_.size()) result += "\n";
  }
  return result;
}

void CodeEditor::clear() {
  lines_.clear();
  lines_.push_back("");
  dirty_ = false;
}

void CodeEditor::tokenizeLine(const std::string& line, std::vector<Token>& tokens) const {
  tokens.clear();
  size_t i = 0;
  size_t n = line.size();

  while (i < n) {
    char c = line[i];

    // Comment %...
    if (c == '%') {
      tokens.push_back({TokenType::Comment, i, n - i});
      break;
    }

    // String literal: '...' or "..."
    if (c == '\'' || c == '"') {
      char quote = c;
      size_t start = i++;
      while (i < n && line[i] != quote) {
        if (line[i] == '\\' && i + 1 < n) i++;
        i++;
      }
      if (i < n) i++;
      tokens.push_back({TokenType::String, start, i - start});
      continue;
    }

    // Whitespace
    if (std::isspace(static_cast<unsigned char>(c))) {
      tokens.push_back({TokenType::Normal, i, 1});
      i++;
      continue;
    }

    // Numbers
    if (std::isdigit(static_cast<unsigned char>(c)) ||
        (c == '.' && i + 1 < n && std::isdigit(static_cast<unsigned char>(line[i + 1])))) {
      size_t start = i;
      while (i < n && (std::isdigit(static_cast<unsigned char>(line[i])) || line[i] == '.' ||
                       line[i] == 'e' || line[i] == 'E' || line[i] == 'i')) {
        if ((line[i] == 'e' || line[i] == 'E') && i + 1 < n && (line[i + 1] == '+' || line[i + 1] == '-')) {
          i++;
        }
        i++;
      }
      tokens.push_back({TokenType::Number, start, i - start});
      continue;
    }

    // Identifiers (keywords, builtins, variables)
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      size_t start = i;
      while (i < n && isIdentChar(line[i])) i++;
      std::string word = line.substr(start, i - start);
      if (KEYWORDS.find(word) != KEYWORDS.end()) {
        tokens.push_back({TokenType::Keyword, start, i - start});
      } else if (BUILTINS.find(word) != BUILTINS.end()) {
        tokens.push_back({TokenType::Builtin, start, i - start});
      } else {
        tokens.push_back({TokenType::Normal, start, i - start});
      }
      continue;
    }

    // Operators / Delimiters
    tokens.push_back({TokenType::Operator, i, 1});
    i++;
  }
}

void CodeEditor::render(const char* title, bool* p_open) {
  ImGui::Begin(title, p_open);

  // Status and quick action toolbar
  if (ImGui::Button("Clear")) {
    clear();
  }
  ImGui::SameLine();
  ImGui::TextDisabled("Lines: %zu", lines_.size());

  ImGui::Separator();

  static bool viewSyntax = false;
  if (ImGui::RadioButton("Source Edit", !viewSyntax)) viewSyntax = false;
  ImGui::SameLine();
  if (ImGui::RadioButton("Syntax Highlight View", viewSyntax)) viewSyntax = true;

  ImGui::Separator();

  ImVec2 avail = ImGui::GetContentRegionAvail();
  float gutterWidth = showLineNumbers ? 45.0f : 0.0f;

  if (viewSyntax) {
    // Syntax Highlighted View
    ImGui::BeginChild("SyntaxHighlightedRegion", avail, false, ImGuiWindowFlags_HorizontalScrollbar);
    std::vector<Token> tokens;
    for (size_t lineIdx = 0; lineIdx < lines_.size(); ++lineIdx) {
      if (showLineNumbers) {
        ImGui::TextDisabled("%3zu | ", lineIdx + 1);
        ImGui::SameLine();
      }

      const std::string& line = lines_[lineIdx];
      if (line.empty()) {
        ImGui::NewLine();
        continue;
      }

      tokenizeLine(line, tokens);
      for (size_t tIdx = 0; tIdx < tokens.size(); ++tIdx) {
        const auto& tok = tokens[tIdx];
        std::string part = line.substr(tok.start, tok.length);

        ImVec4 color(0.1f, 0.1f, 0.1f, 1.0f);
        switch (tok.type) {
          case TokenType::Keyword:
            color = ImVec4(0.0f, 0.4f, 0.85f, 1.0f); // Blue
            break;
          case TokenType::Builtin:
            color = ImVec4(0.0f, 0.55f, 0.55f, 1.0f); // Teal
            break;
          case TokenType::Comment:
            color = ImVec4(0.13f, 0.55f, 0.13f, 1.0f); // Green
            break;
          case TokenType::String:
            color = ImVec4(0.65f, 0.15f, 0.15f, 1.0f); // Burgundy
            break;
          case TokenType::Number:
            color = ImVec4(0.75f, 0.40f, 0.0f, 1.0f); // Dark Orange
            break;
          case TokenType::Operator:
            color = ImVec4(0.35f, 0.35f, 0.35f, 1.0f); // Gray
            break;
          default:
            color = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
            break;
        }

        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextUnformatted(part.c_str());
        ImGui::PopStyleColor();

        if (tIdx + 1 < tokens.size()) {
          ImGui::SameLine(0.0f, 0.0f);
        }
      }
    }
    ImGui::EndChild();
  } else {
    // Multi-line editor buffer syncing
    static std::string fullText;
    fullText = getText();
    static std::vector<char> buffer;
    buffer.resize(std::max(fullText.size() + 4096, size_t(32768)));
    std::memcpy(buffer.data(), fullText.c_str(), fullText.size() + 1);

    if (showLineNumbers) {
      ImGui::BeginChild("Gutter", ImVec2(gutterWidth, avail.y), false, ImGuiWindowFlags_NoScrollbar);
      for (size_t i = 1; i <= lines_.size(); ++i) {
        ImGui::TextDisabled("%3zu", i);
      }
      ImGui::EndChild();
      ImGui::SameLine();
    }

    ImGuiInputTextFlags flags = ImGuiInputTextFlags_AllowTabInput;
    if (ImGui::InputTextMultiline("##CodeContent", buffer.data(), buffer.size(),
                                  ImVec2(avail.x - gutterWidth, avail.y), flags)) {
      setText(buffer.data());
      dirty_ = true;
    }
  }

  ImGui::End();
}

} // namespace openmat::ide
