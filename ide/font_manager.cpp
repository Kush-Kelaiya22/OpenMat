#include "font_manager.hpp"
#include <filesystem>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include "imgui_impl_opengl3.h"

namespace openmat::ide {

FontManager::FontManager() {
  scanSystemFonts();
}

void FontManager::scanSystemFonts() {
  fonts_.clear();
  namespace fs = std::filesystem;

  std::vector<std::string> searchDirs;

  // 1. User local fonts (often contains user-installed fonts like JetBrains Mono)
#ifdef _WIN32
  const char* localAppData = std::getenv("LOCALAPPDATA");
  if (localAppData) {
    fs::path userFontDir = fs::path(localAppData) / "Microsoft" / "Windows" / "Fonts";
    if (fs::exists(userFontDir)) {
      searchDirs.push_back(userFontDir.string());
    }
  }
  searchDirs.push_back("C:\\Windows\\Fonts");
#else
  searchDirs.push_back("/usr/share/fonts");
  searchDirs.push_back("/usr/local/share/fonts");
#endif

  // Priority font keywords to discover first
  std::vector<std::pair<std::string, std::string>> preferred = {
      {"JetBrains Mono", "JetBrainsMono"},
      {"Calibri", "calibri.ttf"},
      {"Cascadia Code", "CascadiaCode.ttf"},
      {"Consolas", "consola.ttf"},
      {"Segoe UI", "segoeui.ttf"},
      {"Arial", "arial.ttf"}};

  for (const auto& [disp, needle] : preferred) {
    for (const auto& dir : searchDirs) {
      std::error_code ec;
      if (!fs::exists(dir, ec)) continue;
      for (const auto& entry : fs::directory_iterator(dir, ec)) {
        std::string filename = entry.path().filename().string();
        std::string lowerFile = filename;
        std::transform(lowerFile.begin(), lowerFile.end(), lowerFile.begin(), ::tolower);
        std::string lowerNeedle = needle;
        std::transform(lowerNeedle.begin(), lowerNeedle.end(), lowerNeedle.begin(), ::tolower);

        if (lowerFile.find(lowerNeedle) != std::string::npos &&
            (lowerFile.ends_with(".ttf") || lowerFile.ends_with(".otf"))) {
          // Avoid duplicate display names
          bool exists = false;
          for (const auto& f : fonts_) {
            if (f.displayName == disp) {
              exists = true;
              break;
            }
          }
          if (!exists) {
            fonts_.push_back({disp, entry.path().string()});
          }
        }
      }
    }
  }

  // Scan remaining system fonts
  for (const auto& dir : searchDirs) {
    std::error_code ec;
    if (!fs::exists(dir, ec)) continue;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
      if (fonts_.size() >= 40) break; // keep list reasonable
      std::string filename = entry.path().filename().string();
      std::string ext = entry.path().extension().string();
      std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
      if (ext == ".ttf") {
        std::string stem = entry.path().stem().string();
        bool alreadyAdded = false;
        for (const auto& f : fonts_) {
          if (f.filePath == entry.path().string()) {
            alreadyAdded = true;
            break;
          }
        }
        if (!alreadyAdded) {
          fonts_.push_back({stem, entry.path().string()});
        }
      }
    }
  }

  // Default selection: JetBrains Mono if present, otherwise Calibri (or first available)
  selectedIndex_ = 0;
  for (size_t i = 0; i < fonts_.size(); ++i) {
    if (fonts_[i].displayName == "JetBrains Mono" || fonts_[i].displayName == "Calibri") {
      selectedIndex_ = static_cast<int>(i);
      break;
    }
  }

  dirty_ = true;
}

void FontManager::setSelectedFont(int index) {
  if (index >= 0 && index < static_cast<int>(fonts_.size())) {
    if (selectedIndex_ != index) {
      selectedIndex_ = index;
      dirty_ = true;
    }
  }
}

void FontManager::setFontSize(float size) {
  if (size >= 10.0f && size <= 36.0f) {
    if (fontSize_ != size) {
      fontSize_ = size;
      dirty_ = true;
    }
  }
}

bool FontManager::updateFontIfNeeded() {
  if (!dirty_ && appliedIndex_ == selectedIndex_ && appliedSize_ == fontSize_) {
    return false;
  }
  if (fonts_.empty()) {
    return false;
  }

  ImGuiIO& io = ImGui::GetIO();
  io.Fonts->Clear();

  const auto& fontEntry = fonts_[selectedIndex_];
  ImFont* font = io.Fonts->AddFontFromFileTTF(fontEntry.filePath.c_str(), fontSize_);
  if (!font) {
    // Fallback to default imgui font if file cannot be loaded
    io.Fonts->AddFontDefault();
  }

  ImGui_ImplOpenGL3_DestroyDeviceObjects();
  ImGui_ImplOpenGL3_CreateDeviceObjects();

  // Free raw TTF file memory buffers from CPU RAM once GPU texture is created
  io.Fonts->ClearInputData();

  appliedIndex_ = selectedIndex_;
  appliedSize_ = fontSize_;
  dirty_ = false;
  return true;
}

} // namespace openmat::ide
