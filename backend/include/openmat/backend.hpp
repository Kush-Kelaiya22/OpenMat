#pragma once
#include <string>
#include <cstddef>

namespace openmat::backend {

enum class DeviceType {
  CPU,
  CUDA
};

struct DeviceInfo {
  bool hasCuda = false;
  std::string deviceName = "Host CPU";
  std::string computeCapability = "";
  size_t totalMemoryBytes = 0;
  size_t freeMemoryBytes = 0;
};

// Query whether CUDA is compiled in and accessible
bool isCudaAvailable();

// Get active device info (matches MATLAB gpuDevice())
DeviceInfo getDeviceInfo();

// Description string for display in CLI/IDE
std::string getDeviceDescription();

// Resource-aware automatic GPU offloading
bool isAutoGpuEnabled();
void setAutoGpuEnabled(bool enabled);
bool shouldOffloadToGpu(size_t elements);

// Memory management
void* allocateMemory(size_t bytes, DeviceType device = DeviceType::CPU);
void freeMemory(void* ptr, DeviceType device = DeviceType::CPU);
void copyMemory(void* dst, const void* src, size_t bytes, DeviceType dstDev, DeviceType srcDev);

} // namespace openmat::backend
