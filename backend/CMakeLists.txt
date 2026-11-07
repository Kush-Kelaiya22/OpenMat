add_library(openmat_backend STATIC)

target_include_directories(openmat_backend PUBLIC
  include
)

if(OPENMAT_CUDA)
  target_sources(openmat_backend PRIVATE src/backend_cuda.cu)
  target_compile_definitions(openmat_backend PUBLIC OPENMAT_HAS_CUDA=1)
  target_link_libraries(openmat_backend PUBLIC CUDA::cudart CUDA::cublas)
  set_target_properties(openmat_backend PROPERTIES CUDA_ARCHITECTURES "all-major")
else()
  target_sources(openmat_backend PRIVATE src/backend_cpu.cpp)
endif()
