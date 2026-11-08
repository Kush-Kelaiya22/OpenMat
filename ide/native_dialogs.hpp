#pragma once
#include <string>
#include <vector>
#include <utility>

namespace openmat::ide {

// Native OS Open File Dialog (Windows IFileOpenDialog)
// Filters format: { {"MATLAB Files (*.m;*.mat)", "*.m;*.mat"}, {"All Files (*.*)", "*.*"} }
std::string openNativeFileDialog(const std::string& title = "Open File",
                                const std::string& defaultPath = "",
                                const std::vector<std::pair<std::string, std::string>>& filters = {
                                    {"MATLAB Files (*.m;*.mat)", "*.m;*.mat"},
                                    {"MATLAB Code (*.m)", "*.m"},
                                    {"MATLAB Data (*.mat)", "*.mat"},
                                    {"All Files (*.*)", "*.*"}
                                });

// Native OS Save File Dialog (Windows IFileSaveDialog)
std::string saveNativeFileDialog(const std::string& title = "Save File As",
                                const std::string& defaultPath = "",
                                const std::string& defaultFileName = "untitled.m",
                                const std::vector<std::pair<std::string, std::string>>& filters = {
                                    {"MATLAB Code (*.m)", "*.m"},
                                    {"All Files (*.*)", "*.*"}
                                });

// Native OS Open Folder Dialog (Windows IFileOpenDialog with FOS_PICKFOLDERS)
std::string openNativeFolderDialog(const std::string& title = "Select Working Folder",
                                  const std::string& defaultPath = "");

} // namespace openmat::ide
