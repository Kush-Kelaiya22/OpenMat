#include "openmat/backend.hpp"
#include <cuda_runtime.h>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace openmat::backend {

bool isCudaAvailable() {
  int count = 0;
  cudaError_t err = cudaGetDeviceCount(&count);
  return (err == cudaSuccess && count > 0);
}

DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  int count = 0;
  if (cudaGetDeviceCount(&count) != cudaSuccess || count <= 0) {
    info.hasCuda = false;
    info.deviceName = "Host CPU (No CUDA devices found)";
    return info;
  }

  cudaDeviceProp prop{};
  int currentDev = 0;
  cudaGetDevice(&currentDev);
  if (cudaGetDeviceProperties(&prop, currentDev) == cudaSuccess) {
    info.hasCuda = true;
    info.deviceName = prop.name;
    info.computeCapability = std::to_string(prop.major) + "." + std::to_string(prop.minor);
    size_t freeMem = 0, totalMem = 0;
    cudaMemGetInfo(&freeMem, &totalMem);
    info.totalMemoryBytes = totalMem;
    info.freeMemoryBytes = freeMem;
  }
  return info;
}

std::string getDeviceDescription() {
  if (!isCudaAvailable()) {
    return "CUDA enabled in build, but no compatible NVIDIA GPU detected.";
  }
  auto info = getDeviceInfo();
  std::ostringstream ss;
  ss << "CUDA Device: " << info.deviceName 
     << " (Compute " << info.computeCapability << ", "
     << (info.totalMemoryBytes / (1024 * 1024)) << " MB VRAM, "
     << (info.freeMemoryBytes / (1024 * 1024)) << " MB Free)";
  return ss.str();
}

void* allocateMemory(size_t bytes, DeviceType device) {
  if (device == DeviceType::CUDA && isCudaAvailable()) {
    void* devPtr = nullptr;
    if (cudaMalloc(&devPtr, bytes) == cudaSuccess) {
      return devPtr;
    }
  }
  return std::malloc(bytes);
}

void freeMemory(void* ptr, DeviceType device) {
  if (!ptr) return;
  if (device == DeviceType::CUDA && isCudaAvailable()) {
    cudaFree(ptr);
    return;
  }
  std::free(ptr);
}

void copyMemory(void* dst, const void* src, size_t bytes, DeviceType dstDev, DeviceType srcDev) {
  if (!dst || !src || bytes == 0) return;
  if (dstDev == DeviceType::CPU && srcDev == DeviceType::CPU) {
    std::memcpy(dst, src, bytes);
  } else if (dstDev == DeviceType::CUDA && srcDev == DeviceType::CPU) {
    cudaMemcpy(dst, src, bytes, cudaMemcpyHostToDevice);
  } else if (dstDev == DeviceType::CPU && srcDev == DeviceType::CUDA) {
    cudaMemcpy(dst, src, bytes, cudaMemcpyDeviceToHost);
  } else if (dstDev == DeviceType::CUDA && srcDev == DeviceType::CUDA) {
    cudaMemcpy(dst, src, bytes, cudaMemcpyDeviceToDevice);
  }
}

} // namespace openmat::backend
