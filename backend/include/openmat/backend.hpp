#pragma once
#include <string>
#include <cstddef>
#include <cstdint>

namespace openmat::backend {

enum class DeviceType {
  CPU,
  CUDA,
  DGPU
};

enum class GpuClass {
  CPU_ONLY,
  INTEGRATED_GPU,
  DISCRETE_GPU
};

struct DeviceInfo {
  bool hasGpu = false;
  bool hasCuda = false;
  bool isDiscrete = false;          // Dedicated VRAM >= 512 MB (e.g. RTX 4070, RX 7800, Arc A770)
  GpuClass gpuClass = GpuClass::CPU_ONLY;
  std::string gpuClassStr = "CPU";  // "dGPU", "iGPU", "CPU"
  std::string deviceName = "Host CPU (Eigen 3.4 / C++20)";
  std::string vendor = "";          // "NVIDIA", "AMD", "Intel", etc.
  std::string computeCapability = "";
  std::string driverType = "CPU (SIMD / Eigen 3.4)"; // "CUDA", "DirectCompute / DXGI", "Host CPU"
  size_t totalMemoryBytes = 0;      // Dedicated VRAM bytes
  size_t sharedMemoryBytes = 0;     // Shared system memory bytes
  size_t freeMemoryBytes = 0;
  bool renderAccelerated = false;   // True if OpenGL is using hardware GPU
  std::string renderRenderer = "";  // e.g. "NVIDIA GeForce RTX 4070 Laptop GPU / PCIe / SSE2"
  std::string renderVendor = "";
  std::string renderVersion = "";
};

// Query whether any discrete GPU (dGPU) is detected and available
bool isDgpuAvailable();

// Query whether CUDA is compiled in and accessible
bool isCudaAvailable();

// Get active device info (matches MATLAB gpuDevice())
DeviceInfo getDeviceInfo();

// Description string for display in CLI/IDE
std::string getDeviceDescription();

// Set OpenGL renderer information from GLFW/GL context
void setRenderGpuInfo(const std::string& renderer, const std::string& vendor, const std::string& version);
std::string getRenderGpuDescription();

// Resource-aware automatic GPU offloading
bool isAutoGpuEnabled();
void setAutoGpuEnabled(bool enabled);
bool shouldOffloadToGpu(size_t elements);

// Memory management
void* allocateMemory(size_t bytes, DeviceType device = DeviceType::CPU);
void freeMemory(void* ptr, DeviceType device = DeviceType::CPU);
void copyMemory(void* dst, const void* src, size_t bytes, DeviceType dstDev, DeviceType srcDev);

} // namespace openmat::backend
