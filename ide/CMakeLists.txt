add_executable(openmat_ide WIN32
  main.cpp
  app.cpp
  font_manager.cpp
  editor.cpp
  cmd_terminal.cpp
  plot2d.cpp
  plot3d.cpp
  media_export.cpp
  settings_panel.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit/TextEditor.cpp
)

target_include_directories(openmat_ide PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit
  ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
)

target_link_libraries(openmat_ide PRIVATE
  openmat_core
  imgui
  implot
)

if(WIN32)
  target_link_libraries(openmat_ide PRIVATE mfplat mfreadwrite mfuuid ole32)
endif()

if(MSVC)
  set_target_properties(openmat_ide PROPERTIES LINK_FLAGS "/ENTRY:mainCRTStartup")
endif()
