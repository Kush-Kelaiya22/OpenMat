#include "openmat/backend.hpp"
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <iostream>
#include <cstdint>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace openmat::backend {

namespace {

typedef int (*cuInit_t)(unsigned int);
typedef int (*cuDeviceGetCount_t)(int*);
typedef int (*cuDeviceGet_t)(int*, int);
typedef int (*cuDeviceGetName_t)(char*, int, int);
typedef int (*cuDeviceTotalMem_t)(size_t*, int);
typedef int (*cuCtxCreate_t)(void**, unsigned int, int);
typedef int (*cuMemAlloc_t)(uint64_t*, size_t);
typedef int (*cuMemFree_t)(uint64_t);
typedef int (*cuMemcpyHtoD_t)(uint64_t, const void*, size_t);
typedef int (*cuMemcpyDtoH_t)(void*, uint64_t, size_t);
typedef int (*cuMemcpyDtoD_t)(uint64_t, uint64_t, size_t);

struct CudaDriver {
  HMODULE handle = nullptr;
  cuInit_t cuInit = nullptr;
  cuDeviceGetCount_t cuDeviceGetCount = nullptr;
  cuDeviceGet_t cuDeviceGet = nullptr;
  cuDeviceGetName_t cuDeviceGetName = nullptr;
  cuDeviceTotalMem_t cuDeviceTotalMem = nullptr;
  cuCtxCreate_t cuCtxCreate = nullptr;
  cuMemAlloc_t cuMemAlloc = nullptr;
  cuMemFree_t cuMemFree = nullptr;
  cuMemcpyHtoD_t cuMemcpyHtoD = nullptr;
  cuMemcpyDtoH_t cuMemcpyDtoH = nullptr;
  cuMemcpyDtoD_t cuMemcpyDtoD = nullptr;

  bool initialized = false;
  bool available = false;
  int deviceCount = 0;
  void* context = nullptr;

  void ensureInit() {
    if (initialized) return;
    initialized = true;

    handle = LoadLibraryA("nvcuda.dll");
    if (!handle) {
      available = false;
      return;
    }

    cuInit = (cuInit_t)GetProcAddress(handle, "cuInit");
    cuDeviceGetCount = (cuDeviceGetCount_t)GetProcAddress(handle, "cuDeviceGetCount");
    cuDeviceGet = (cuDeviceGet_t)GetProcAddress(handle, "cuDeviceGet");
    cuDeviceGetName = (cuDeviceGetName_t)GetProcAddress(handle, "cuDeviceGetName");
    cuDeviceTotalMem = (cuDeviceTotalMem_t)GetProcAddress(handle, "cuDeviceTotalMem_v2");
    if (!cuDeviceTotalMem) cuDeviceTotalMem = (cuDeviceTotalMem_t)GetProcAddress(handle, "cuDeviceTotalMem");
    cuCtxCreate = (cuCtxCreate_t)GetProcAddress(handle, "cuCtxCreate_v2");
    if (!cuCtxCreate) cuCtxCreate = (cuCtxCreate_t)GetProcAddress(handle, "cuCtxCreate");
    cuMemAlloc = (cuMemAlloc_t)GetProcAddress(handle, "cuMemAlloc_v2");
    if (!cuMemAlloc) cuMemAlloc = (cuMemAlloc_t)GetProcAddress(handle, "cuMemAlloc");
    cuMemFree = (cuMemFree_t)GetProcAddress(handle, "cuMemFree_v2");
    if (!cuMemFree) cuMemFree = (cuMemFree_t)GetProcAddress(handle, "cuMemFree");
    cuMemcpyHtoD = (cuMemcpyHtoD_t)GetProcAddress(handle, "cuMemcpyHtoD_v2");
    if (!cuMemcpyHtoD) cuMemcpyHtoD = (cuMemcpyHtoD_t)GetProcAddress(handle, "cuMemcpyHtoD");
    cuMemcpyDtoH = (cuMemcpyDtoH_t)GetProcAddress(handle, "cuMemcpyDtoH_v2");
    if (!cuMemcpyDtoH) cuMemcpyDtoH = (cuMemcpyDtoH_t)GetProcAddress(handle, "cuMemcpyDtoH");
    cuMemcpyDtoD = (cuMemcpyDtoD_t)GetProcAddress(handle, "cuMemcpyDtoD_v2");
    if (!cuMemcpyDtoD) cuMemcpyDtoD = (cuMemcpyDtoD_t)GetProcAddress(handle, "cuMemcpyDtoD");

    if (!cuInit || !cuDeviceGetCount || cuInit(0) != 0) {
      available = false;
      return;
    }

    int count = 0;
    if (cuDeviceGetCount(&count) != 0 || count <= 0) {
      available = false;
      return;
    }

    deviceCount = count;
    available = true;

    // Create context on primary device 0 if possible
    if (cuCtxCreate && cuDeviceGet) {
      int dev = 0;
      if (cuDeviceGet(&dev, 0) == 0) {
        cuCtxCreate(&context, 0, dev);
      }
    }
  }
};

CudaDriver& getDriver() {
  static CudaDriver driver;
  driver.ensureInit();
  return driver;
}

} // namespace

static bool g_autoGpuEnabled = true;

bool isAutoGpuEnabled() {
  return g_autoGpuEnabled;
}

void setAutoGpuEnabled(bool enabled) {
  g_autoGpuEnabled = enabled;
}

bool shouldOffloadToGpu(size_t elements) {
  return g_autoGpuEnabled && isCudaAvailable() && (elements >= 65536);
}

bool isCudaAvailable() {
  return getDriver().available;
}

DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  auto& drv = getDriver();
  if (!drv.available) {
    info.hasCuda = false;
    info.deviceName = "Host CPU (Eigen 3.4 / C++20)";
    return info;
  }

  info.hasCuda = true;
  char name[256] = "NVIDIA CUDA Device";
  if (drv.cuDeviceGetName) {
    drv.cuDeviceGetName(name, sizeof(name), 0);
  }
  info.deviceName = name;

  size_t totalMem = 0;
  if (drv.cuDeviceTotalMem) {
    drv.cuDeviceTotalMem(&totalMem, 0);
  }
  info.totalMemoryBytes = totalMem;
  info.freeMemoryBytes = totalMem; // approximate
  return info;
}

std::string getDeviceDescription() {
  auto info = getDeviceInfo();
  if (!info.hasCuda) {
    return "Backend: CPU (Eigen 3.4 / C++20). GPU acceleration dynamically activates when an NVIDIA GPU is detected.";
  }
  std::ostringstream ss;
  ss << "Backend: CUDA (" << info.deviceName << ", "
     << (info.totalMemoryBytes / (1024 * 1024)) << " MB VRAM)";
  return ss.str();
}

void* allocateMemory(size_t bytes, DeviceType device) {
  if (device == DeviceType::CUDA && isCudaAvailable()) {
    auto& drv = getDriver();
    if (drv.cuMemAlloc) {
      uint64_t dptr = 0;
      if (drv.cuMemAlloc(&dptr, bytes) == 0 && dptr != 0) {
        return reinterpret_cast<void*>(static_cast<uintptr_t>(dptr));
      }
    }
  }
  return std::malloc(bytes);
}

void freeMemory(void* ptr, DeviceType device) {
  if (!ptr) return;
  if (device == DeviceType::CUDA && isCudaAvailable()) {
    auto& drv = getDriver();
    if (drv.cuMemFree) {
      uint64_t dptr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(ptr));
      drv.cuMemFree(dptr);
      return;
    }
  }
  std::free(ptr);
}

void copyMemory(void* dst, const void* src, size_t bytes, DeviceType dstDev, DeviceType srcDev) {
  if (!dst || !src || bytes == 0) return;
  auto& drv = getDriver();

  if (dstDev == DeviceType::CPU && srcDev == DeviceType::CPU) {
    std::memcpy(dst, src, bytes);
  } else if (dstDev == DeviceType::CUDA && srcDev == DeviceType::CPU && drv.available && drv.cuMemcpyHtoD) {
    uint64_t dptr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst));
    drv.cuMemcpyHtoD(dptr, src, bytes);
  } else if (dstDev == DeviceType::CPU && srcDev == DeviceType::CUDA && drv.available && drv.cuMemcpyDtoH) {
    uint64_t sptr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(src));
    drv.cuMemcpyDtoH(dst, sptr, bytes);
  } else if (dstDev == DeviceType::CUDA && srcDev == DeviceType::CUDA && drv.available && drv.cuMemcpyDtoD) {
    uint64_t dptr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst));
    uint64_t sptr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(src));
    drv.cuMemcpyDtoD(dptr, sptr, bytes);
  } else {
    std::memcpy(dst, src, bytes);
  }
}

} // namespace openmat::backend

#else
// Non-Windows fallback (Linux/macOS)
namespace openmat::backend {
static bool g_autoGpuEnabled = true;

bool isAutoGpuEnabled() {
  return g_autoGpuEnabled;
}

void setAutoGpuEnabled(bool enabled) {
  g_autoGpuEnabled = enabled;
}

bool shouldOffloadToGpu(size_t elements) {
  return g_autoGpuEnabled && isCudaAvailable() && (elements >= 65536);
}

bool isCudaAvailable() { return false; }
DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  info.hasCuda = false;
  info.deviceName = "Host CPU (Eigen 3.4 / C++20)";
  return info;
}
std::string getDeviceDescription() {
  return "Backend: CPU (Eigen 3.4 / C++20)";
}
void* allocateMemory(size_t bytes, DeviceType) { return std::malloc(bytes); }
void freeMemory(void* ptr, DeviceType) { std::free(ptr); }
void copyMemory(void* dst, const void* src, size_t bytes, DeviceType, DeviceType) { std::memcpy(dst, src, bytes); }
} // namespace openmat::backend
#endif
