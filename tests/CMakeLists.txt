add_executable(openmat_tests test_all.cpp)

target_link_libraries(openmat_tests PRIVATE
  openmat_core
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(openmat_tests)

if(OPENMAT_BUILD_IDE)
  add_executable(test_plot2d_gui
    test_plot2d_gui.cpp
    ../ide/plot2d.cpp
    ../ide/editor.cpp
    ../ide/media_export.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit/TextEditor.cpp
  )
  target_include_directories(test_plot2d_gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../ide
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ImGuiColorTextEdit
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
  )
  target_link_libraries(test_plot2d_gui PRIVATE
    openmat_core
    imgui
    implot
    GTest::gtest_main
  )
  if(WIN32)
    target_link_libraries(test_plot2d_gui PRIVATE mfplat mfreadwrite mfuuid ole32)
  endif()
  gtest_discover_tests(test_plot2d_gui)

  add_executable(test_plot3d_gui
    test_plot3d_gui.cpp
    ../ide/plot3d.cpp
    ../ide/media_export.cpp
  )
  target_include_directories(test_plot3d_gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../ide
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
  )
  target_link_libraries(test_plot3d_gui PRIVATE
    openmat_core
    imgui
    implot
    GTest::gtest_main
  )
  if(WIN32)
    target_link_libraries(test_plot3d_gui PRIVATE mfplat mfreadwrite mfuuid ole32)
  endif()
  gtest_discover_tests(test_plot3d_gui)
endif()
