#include "openmat/backend.hpp"
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dxgi.h>

namespace openmat::backend {

namespace {

// -----------------------------------------------------------------------------
// NVIDIA CUDA Driver API Dynamic Binding
// -----------------------------------------------------------------------------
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

CudaDriver& getCudaDriver() {
  static CudaDriver driver;
  driver.ensureInit();
  return driver;
}

// -----------------------------------------------------------------------------
// Universal DXGI GPU Enumeration (Detects ANY dGPU: NVIDIA, AMD, Intel Arc, etc.)
// -----------------------------------------------------------------------------
struct DxgiGpuInfo {
  std::string name;
  std::string vendor;
  uint32_t vendorId = 0;
  size_t dedicatedVram = 0;
  size_t sharedMemory = 0;
  bool isDiscrete = false;
};

std::vector<DxgiGpuInfo> enumerateSystemGpus() {
  std::vector<DxgiGpuInfo> list;
  HMODULE hDxgi = LoadLibraryA("dxgi.dll");
  if (!hDxgi) return list;

  typedef HRESULT (WINAPI *CreateDXGIFactoryFn)(REFIID riid, void **ppFactory);
  CreateDXGIFactoryFn pCreateDXGIFactory = 
      reinterpret_cast<CreateDXGIFactoryFn>(GetProcAddress(hDxgi, "CreateDXGIFactory"));
  if (!pCreateDXGIFactory) {
    FreeLibrary(hDxgi);
    return list;
  }

  static const GUID iid_IDXGIFactory =
      { 0x7b7166ec, 0x21c7, 0x44ae, { 0xb2, 0x1a, 0xc9, 0xae, 0x32, 0x1a, 0xe3, 0x69 } };

  IDXGIFactory* pFactory = nullptr;
  if (SUCCEEDED(pCreateDXGIFactory(iid_IDXGIFactory, reinterpret_cast<void**>(&pFactory))) && pFactory) {
    IDXGIAdapter* pAdapter = nullptr;
    for (UINT i = 0; pFactory->EnumAdapters(i, &pAdapter) != DXGI_ERROR_NOT_FOUND; ++i) {
      DXGI_ADAPTER_DESC desc;
      if (SUCCEEDED(pAdapter->GetDesc(&desc))) {
        // Exclude Microsoft Basic Render Driver / Software rasterizer (VendorId == 0x1414)
        if (desc.VendorId != 0x1414) {
          DxgiGpuInfo gpu;
          char nameBuf[256] = {0};
          WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nameBuf, sizeof(nameBuf) - 1, nullptr, nullptr);
          gpu.name = nameBuf;
          gpu.vendorId = desc.VendorId;
          gpu.dedicatedVram = desc.DedicatedVideoMemory;
          gpu.sharedMemory = desc.SharedSystemMemory;

          if (desc.VendorId == 0x10DE) {
            gpu.vendor = "NVIDIA";
          } else if (desc.VendorId == 0x1002) {
            gpu.vendor = "AMD";
          } else if (desc.VendorId == 0x8086) {
            gpu.vendor = "Intel";
          } else {
            gpu.vendor = "Other";
          }

          // Dedicated VRAM >= 512 MB distinguishes discrete GPU (dGPU) from integrated GPU (iGPU)
          gpu.isDiscrete = (desc.DedicatedVideoMemory >= 512ULL * 1024ULL * 1024ULL);
          list.push_back(gpu);
        }
      }
      pAdapter->Release();
    }
    pFactory->Release();
  }
  FreeLibrary(hDxgi);
  return list;
}

// Global cached rendering hardware info reported by OpenGL context
static std::string g_renderGpuRenderer = "";
static std::string g_renderGpuVendor = "";
static std::string g_renderGpuVersion = "";
static bool g_autoGpuEnabled = true;

} // namespace

void setRenderGpuInfo(const std::string& renderer, const std::string& vendor, const std::string& version) {
  g_renderGpuRenderer = renderer;
  g_renderGpuVendor = vendor;
  g_renderGpuVersion = version;
}

std::string getRenderGpuDescription() {
  if (!g_renderGpuRenderer.empty()) {
    std::ostringstream ss;
    ss << g_renderGpuRenderer;
    if (!g_renderGpuVendor.empty()) ss << " (" << g_renderGpuVendor << ")";
    return ss.str();
  }
  return "OpenGL Hardware Renderer";
}

bool isAutoGpuEnabled() {
  return g_autoGpuEnabled;
}

void setAutoGpuEnabled(bool enabled) {
  g_autoGpuEnabled = enabled;
}

bool isDgpuAvailable() {
  static const auto gpus = enumerateSystemGpus();
  for (const auto& g : gpus) {
    if (g.isDiscrete) return true;
  }
  return getCudaDriver().available;
}

bool isCudaAvailable() {
  return getCudaDriver().available;
}

bool shouldOffloadToGpu(size_t elements) {
  return g_autoGpuEnabled && (isCudaAvailable() || isDgpuAvailable()) && (elements >= 65536);
}

DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  info.renderAccelerated = !g_renderGpuRenderer.empty();
  info.renderRenderer = g_renderGpuRenderer;
  info.renderVendor = g_renderGpuVendor;
  info.renderVersion = g_renderGpuVersion;

  // 1. Enumerate all adapters via DXGI
  static const auto gpus = enumerateSystemGpus();

  // Search for the best discrete GPU
  const DxgiGpuInfo* bestDgpu = nullptr;
  const DxgiGpuInfo* bestIgpu = nullptr;
  for (const auto& g : gpus) {
    if (g.isDiscrete) {
      if (!bestDgpu || g.dedicatedVram > bestDgpu->dedicatedVram) {
        bestDgpu = &g;
      }
    } else {
      if (!bestIgpu) bestIgpu = &g;
    }
  }

  // 2. Check NVIDIA CUDA driver
  auto& drv = getCudaDriver();

  if (bestDgpu) {
    info.hasGpu = true;
    info.isDiscrete = true;
    info.gpuClass = GpuClass::DISCRETE_GPU;
    info.gpuClassStr = "dGPU";
    info.deviceName = bestDgpu->name;
    info.vendor = bestDgpu->vendor;
    info.totalMemoryBytes = bestDgpu->dedicatedVram;
    info.sharedMemoryBytes = bestDgpu->sharedMemory;
    info.freeMemoryBytes = bestDgpu->dedicatedVram;

    if (drv.available && bestDgpu->vendor == "NVIDIA") {
      info.hasCuda = true;
      info.driverType = "CUDA";
      char name[256] = {0};
      if (drv.cuDeviceGetName && drv.cuDeviceGetName(name, sizeof(name) - 1, 0) == 0 && name[0] != '\0') {
        info.deviceName = name;
      }
      size_t totalMem = 0;
      if (drv.cuDeviceTotalMem && drv.cuDeviceTotalMem(&totalMem, 0) == 0 && totalMem > 0) {
        info.totalMemoryBytes = totalMem;
        info.freeMemoryBytes = totalMem;
      }
    } else {
      info.driverType = "DirectCompute / DXGI (dGPU)";
    }
    return info;
  }

  if (drv.available) {
    info.hasGpu = true;
    info.hasCuda = true;
    info.isDiscrete = true;
    info.gpuClass = GpuClass::DISCRETE_GPU;
    info.gpuClassStr = "dGPU";
    char name[256] = "NVIDIA CUDA Device";
    if (drv.cuDeviceGetName) drv.cuDeviceGetName(name, sizeof(name) - 1, 0);
    info.deviceName = name;
    info.vendor = "NVIDIA";
    info.driverType = "CUDA";
    size_t totalMem = 0;
    if (drv.cuDeviceTotalMem) drv.cuDeviceTotalMem(&totalMem, 0);
    info.totalMemoryBytes = totalMem;
    info.freeMemoryBytes = totalMem;
    return info;
  }

  // Fallback: Check if an integrated GPU exists
  if (bestIgpu) {
    info.hasGpu = true;
    info.isDiscrete = false;
    info.gpuClass = GpuClass::INTEGRATED_GPU;
    info.gpuClassStr = "iGPU";
    info.deviceName = bestIgpu->name;
    info.vendor = bestIgpu->vendor;
    info.driverType = "Integrated Graphics / CPU Fallback";
    info.totalMemoryBytes = bestIgpu->dedicatedVram;
    info.sharedMemoryBytes = bestIgpu->sharedMemory;
    info.freeMemoryBytes = bestIgpu->dedicatedVram;
    return info;
  }

  // Pure CPU mode fallback
  info.hasGpu = false;
  info.isDiscrete = false;
  info.gpuClass = GpuClass::CPU_ONLY;
  info.gpuClassStr = "CPU";
  info.deviceName = "Host CPU (Eigen 3.4 / C++20 SIMD)";
  info.vendor = "Host System";
  info.driverType = "CPU SIMD AVX2/FMA";
  info.totalMemoryBytes = 0;
  info.sharedMemoryBytes = 0;
  info.freeMemoryBytes = 0;
  return info;
}

std::string getDeviceDescription() {
  auto info = getDeviceInfo();
  std::ostringstream ss;
  if (info.isDiscrete) {
    ss << "GPU Device (dGPU):\n"
       << "  Name:                  " << info.deviceName << "\n"
       << "  Vendor:                " << info.vendor << "\n"
       << "  Class:                 Discrete GPU (dGPU)\n"
       << "  Driver Backend:        " << info.driverType << "\n"
       << "  Dedicated VRAM:        " << (info.totalMemoryBytes / (1024 * 1024)) << " MB (" << info.totalMemoryBytes << " bytes)\n"
       << "  Shared System Memory:  " << (info.sharedMemoryBytes / (1024 * 1024)) << " MB\n";
    if (info.renderAccelerated && !info.renderRenderer.empty()) {
      ss << "  OpenGL Renderer:       " << info.renderRenderer << "\n";
    }
  } else if (info.gpuClass == GpuClass::INTEGRATED_GPU) {
    ss << "GPU Device (iGPU):\n"
       << "  Name:                  " << info.deviceName << "\n"
       << "  Vendor:                " << info.vendor << "\n"
       << "  Class:                 Integrated GPU (iGPU)\n"
       << "  Compute Fallback:      Host CPU (Eigen 3.4 / C++20 SIMD)\n"
       << "  Dedicated VRAM:        " << (info.totalMemoryBytes / (1024 * 1024)) << " MB\n"
       << "  Shared System Memory:  " << (info.sharedMemoryBytes / (1024 * 1024)) << " MB\n";
  } else {
    ss << "Compute Engine: Host CPU (Eigen 3.4 / C++20 SIMD)\n"
       << "  Status:                Active (No discrete GPU detected, CPU fallback engaged)\n";
  }
  return ss.str();
}

void* allocateMemory(size_t bytes, DeviceType device) {
  if (device == DeviceType::CUDA && isCudaAvailable()) {
    auto& drv = getCudaDriver();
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
    auto& drv = getCudaDriver();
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
  auto& drv = getCudaDriver();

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

void setRenderGpuInfo(const std::string&, const std::string&, const std::string&) {}
std::string getRenderGpuDescription() { return "OpenGL Hardware Renderer"; }
bool isAutoGpuEnabled() { return g_autoGpuEnabled; }
void setAutoGpuEnabled(bool enabled) { g_autoGpuEnabled = enabled; }
bool isDgpuAvailable() { return false; }
bool isCudaAvailable() { return false; }
bool shouldOffloadToGpu(size_t) { return false; }

DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  info.hasGpu = false;
  info.isDiscrete = false;
  info.gpuClass = GpuClass::CPU_ONLY;
  info.gpuClassStr = "CPU";
  info.deviceName = "Host CPU (Eigen 3.4 / C++20)";
  info.driverType = "CPU SIMD";
  return info;
}

std::string getDeviceDescription() {
  return "Backend: CPU (Eigen 3.4 / C++20 SIMD)";
}

void* allocateMemory(size_t bytes, DeviceType) { return std::malloc(bytes); }
void freeMemory(void* ptr, DeviceType) { std::free(ptr); }
void copyMemory(void* dst, const void* src, size_t bytes, DeviceType, DeviceType) { std::memcpy(dst, src, bytes); }
} // namespace openmat::backend
#endif
