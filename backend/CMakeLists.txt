add_library(openmat_backend STATIC
  src/backend.cpp
)

target_include_directories(openmat_backend PUBLIC
  include
)
