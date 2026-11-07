cmake_minimum_required(VERSION 3.25)
project(OpenMat VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(OPENMAT_CUDA        "Build optional CUDA acceleration backend" OFF)
option(OPENMAT_BUILD_IDE   "Build Dear ImGui/GLFW MATLAB-like desktop IDE" ON)
option(OPENMAT_BUILD_TESTS "Build unit tests" ON)

if(MSVC)
  add_compile_options(
    $<$<COMPILE_LANGUAGE:C,CXX>:/W4>
    $<$<COMPILE_LANGUAGE:C,CXX>:/permissive->
    $<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>
    $<$<COMPILE_LANGUAGE:C,CXX>:/MP>
  )
  # Disable noisy warnings from external headers
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(OPENMAT_CUDA)
  enable_language(CUDA)
  find_package(CUDAToolkit REQUIRED)
  set(CMAKE_CUDA_STANDARD 20)
  set(CMAKE_CUDA_STANDARD_REQUIRED ON)
endif()

include(cmake/Dependencies.cmake)

add_subdirectory(backend)
add_subdirectory(core)
add_subdirectory(cli)

if(OPENMAT_BUILD_IDE)
  add_subdirectory(ide)
endif()

if(OPENMAT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
