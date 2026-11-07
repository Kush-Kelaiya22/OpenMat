#include "openmat/backend.hpp"
#include <cstdlib>
#include <cstring>
#include <sstream>

#ifndef OPENMAT_HAS_CUDA
namespace openmat::backend {

bool isCudaAvailable() {
  return false;
}

DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  info.hasCuda = false;
  info.deviceName = "Host CPU (Eigen / C++20)";
  return info;
}

std::string getDeviceDescription() {
  return "CPU Backend (Eigen / C++20 optimized). CUDA disabled or not detected.";
}

void* allocateMemory(size_t bytes, DeviceType /*device*/) {
  return std::malloc(bytes);
}

void freeMemory(void* ptr, DeviceType /*device*/) {
  std::free(ptr);
}

void copyMemory(void* dst, const void* src, size_t bytes, DeviceType /*dstDev*/, DeviceType /*srcDev*/) {
  std::memcpy(dst, src, bytes);
}

} // namespace openmat::backend
#endif
