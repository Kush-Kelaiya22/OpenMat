add_library(openmat_core STATIC
  src/array.cpp
  src/value.cpp
  src/session.cpp
)

target_include_directories(openmat_core PUBLIC
  include
)

target_link_libraries(openmat_core PUBLIC
  eigen
  openmat_backend
)
