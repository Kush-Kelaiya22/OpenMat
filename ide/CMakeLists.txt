add_executable(openmat_ide WIN32
  main.cpp
  app.cpp
)

target_link_libraries(openmat_ide PRIVATE
  openmat_core
  imgui
  implot
)

if(MSVC)
  # Ensure console or standard Windows entry
  set_target_properties(openmat_ide PROPERTIES LINK_FLAGS "/ENTRY:mainCRTStartup")
endif()
