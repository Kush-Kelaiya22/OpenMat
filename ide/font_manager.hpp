#pragma once
#include <string>
#include <vector>
#include "imgui.h"

namespace openmat::ide {

struct FontEntry {
  std::string displayName;
  std::string filePath;
};

class FontManager {
public:
  FontManager();

  void scanSystemFonts();
  const std::vector<FontEntry>& availableFonts() const { return fonts_; }

  int selectedFontIndex() const { return selectedIndex_; }
  float fontSize() const { return fontSize_; }

  void setSelectedFont(int index);
  void setFontSize(float size);

  // Apply or update font in Dear ImGui context
  bool updateFontIfNeeded();
  void markDirty() { dirty_ = true; }

private:
  std::vector<FontEntry> fonts_;
  int selectedIndex_ = 0;
  float fontSize_ = 16.0f;
  float appliedSize_ = 0.0f;
  int appliedIndex_ = -1;
  bool dirty_ = false;
};

} // namespace openmat::ide
