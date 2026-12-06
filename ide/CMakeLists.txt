# ==============================================================================
# OpenMat IDE Subsystem Modules
# ==============================================================================

# Module 1: Common Platform & Native Dialog Services
add_library(openmat_ide_common STATIC
  native_dialogs.cpp
  font_manager.cpp
)
target_include_directories(openmat_ide_common PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
)
target_link_libraries(openmat_ide_common PUBLIC
  imgui
)
if(WIN32)
  target_link_libraries(openmat_ide_common PUBLIC ole32 shell32)
endif()

# Module 2: High-Performance Code Editor & MATLAB Syntax Highlighting Engine
add_library(openmat_ide_editor STATIC
  editor.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit/TextEditor.cpp
)
target_include_directories(openmat_ide_editor PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit
)
target_link_libraries(openmat_ide_editor PUBLIC
  imgui
  openmat_ide_common
  openmat_core
)

# Module 3: Interactive Command Window & Script Execution Terminal
add_library(openmat_ide_terminal STATIC
  cmd_terminal.cpp
)
target_include_directories(openmat_ide_terminal PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(openmat_ide_terminal PUBLIC
  imgui
  openmat_core
)

# Module 4A: Media Export (FFmpeg + Windows Media Foundation + PNG/BMP)
add_library(openmat_ide_media STATIC
  media_export.cpp
)
target_include_directories(openmat_ide_media PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
)
target_link_libraries(openmat_ide_media PUBLIC
  imgui
)
if(WIN32)
  target_link_libraries(openmat_ide_media PUBLIC mfplat mfreadwrite mfuuid ole32 shell32)
endif()

# Module 4B: 2D Interactive Plot Engine
add_library(openmat_ide_plot2d STATIC
  plot2d.cpp
)
target_include_directories(openmat_ide_plot2d PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(openmat_ide_plot2d PUBLIC
  imgui
  implot
  openmat_ide_media
  openmat_core
)

# Module 4C: 3D Interactive Surface & Vector Engine
add_library(openmat_ide_plot3d STATIC
  plot3d.cpp
)
target_include_directories(openmat_ide_plot3d PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(openmat_ide_plot3d PUBLIC
  imgui
  openmat_ide_media
  openmat_core
)

# Module 5: Settings, Theme Palettes & User Preferences
add_library(openmat_ide_settings STATIC
  settings_panel.cpp
)
target_include_directories(openmat_ide_settings PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(openmat_ide_settings PUBLIC
  imgui
  implot
  openmat_ide_common
  openmat_ide_editor
  openmat_ide_plot2d
  openmat_ide_plot3d
)

# Main Application Executable
add_executable(openmat_ide WIN32
  main.cpp
  app.cpp
)

target_include_directories(openmat_ide PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
)

target_link_libraries(openmat_ide PRIVATE
  openmat_ide_common
  openmat_ide_editor
  openmat_ide_terminal
  openmat_ide_plot2d
  openmat_ide_plot3d
  openmat_ide_media
  openmat_ide_settings
  openmat_core
  imgui
  implot
)

if(WIN32)
  target_link_libraries(openmat_ide PRIVATE mfplat mfreadwrite mfuuid ole32 shell32)
endif()

if(MSVC)
  set_target_properties(openmat_ide PROPERTIES LINK_FLAGS "/ENTRY:mainCRTStartup")
endif()
