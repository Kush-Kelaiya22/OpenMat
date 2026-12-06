#include "openmat/backend.hpp"
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <thread>
#include <numeric>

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
// Dynamic OpenCL 1.2+ Loader (Zero SDK dependency, works on NVIDIA/AMD/Intel)
// -----------------------------------------------------------------------------
typedef int32_t cl_int;
typedef uint32_t cl_uint;
typedef uint64_t cl_ulong;
typedef void* cl_platform_id;
typedef void* cl_device_id;
typedef void* cl_context;
typedef void* cl_command_queue;
typedef void* cl_mem;
typedef void* cl_program;
typedef void* cl_kernel;
typedef void* cl_event;

#define CL_DEVICE_TYPE_GPU (1 << 2)
#define CL_MEM_READ_ONLY (1 << 2)
#define CL_MEM_WRITE_ONLY (1 << 1)
#define CL_MEM_COPY_HOST_PTR (1 << 5)

typedef cl_int (__stdcall *clGetPlatformIDs_t)(cl_uint, cl_platform_id*, cl_uint*);
typedef cl_int (__stdcall *clGetDeviceIDs_t)(cl_platform_id, cl_ulong, cl_uint, cl_device_id*, cl_uint*);
typedef cl_context (__stdcall *clCreateContext_t)(const intptr_t*, cl_uint, const cl_device_id*, void*, void*, cl_int*);
typedef cl_command_queue (__stdcall *clCreateCommandQueue_t)(cl_context, cl_device_id, cl_ulong, cl_int*);
typedef cl_mem (__stdcall *clCreateBuffer_t)(cl_context, cl_ulong, size_t, void*, cl_int*);
typedef cl_program (__stdcall *clCreateProgramWithSource_t)(cl_context, cl_uint, const char**, const size_t*, cl_int*);
typedef cl_int (__stdcall *clBuildProgram_t)(cl_program, cl_uint, const cl_device_id*, const char*, void*, void*);
typedef cl_kernel (__stdcall *clCreateKernel_t)(cl_program, const char*, cl_int*);
typedef cl_int (__stdcall *clSetKernelArg_t)(cl_kernel, cl_uint, size_t, const void*);
typedef cl_int (__stdcall *clEnqueueNDRangeKernel_t)(cl_command_queue, cl_kernel, cl_uint, const size_t*, const size_t*, const size_t*, cl_uint, const cl_event*, cl_event*);
typedef cl_int (__stdcall *clEnqueueReadBuffer_t)(cl_command_queue, cl_mem, cl_uint, size_t, size_t, void*, cl_uint, const cl_event*, cl_event*);
typedef cl_int (__stdcall *clFinish_t)(cl_command_queue);
typedef cl_int (__stdcall *clReleaseMemObject_t)(cl_mem);

struct OpenClDriver {
  HMODULE handle = nullptr;
  bool initialized = false;
  bool available = false;
  bool kernelsReady = false;
  cl_device_id device = nullptr;
  cl_context context = nullptr;
  cl_command_queue queue = nullptr;
  cl_program program = nullptr;
  cl_kernel matmulKernel = nullptr;
  cl_kernel elemMulKernel = nullptr;

  clGetPlatformIDs_t clGetPlatformIDs = nullptr;
  clGetDeviceIDs_t clGetDeviceIDs = nullptr;
  clCreateContext_t clCreateContext = nullptr;
  clCreateCommandQueue_t clCreateCommandQueue = nullptr;
  clCreateBuffer_t clCreateBuffer = nullptr;
  clCreateProgramWithSource_t clCreateProgramWithSource = nullptr;
  clBuildProgram_t clBuildProgram = nullptr;
  clCreateKernel_t clCreateKernel = nullptr;
  clSetKernelArg_t clSetKernelArg = nullptr;
  clEnqueueNDRangeKernel_t clEnqueueNDRangeKernel = nullptr;
  clEnqueueReadBuffer_t clEnqueueReadBuffer = nullptr;
  clFinish_t clFinish = nullptr;
  clReleaseMemObject_t clReleaseMemObject = nullptr;

  void ensureInit() {
    if (initialized) return;
    initialized = true;
    handle = LoadLibraryA("OpenCL.dll");
    if (!handle) return;

    clGetPlatformIDs = (clGetPlatformIDs_t)GetProcAddress(handle, "clGetPlatformIDs");
    clGetDeviceIDs = (clGetDeviceIDs_t)GetProcAddress(handle, "clGetDeviceIDs");
    clCreateContext = (clCreateContext_t)GetProcAddress(handle, "clCreateContext");
    clCreateCommandQueue = (clCreateCommandQueue_t)GetProcAddress(handle, "clCreateCommandQueue");
    clCreateBuffer = (clCreateBuffer_t)GetProcAddress(handle, "clCreateBuffer");
    clCreateProgramWithSource = (clCreateProgramWithSource_t)GetProcAddress(handle, "clCreateProgramWithSource");
    clBuildProgram = (clBuildProgram_t)GetProcAddress(handle, "clBuildProgram");
    clCreateKernel = (clCreateKernel_t)GetProcAddress(handle, "clCreateKernel");
    clSetKernelArg = (clSetKernelArg_t)GetProcAddress(handle, "clSetKernelArg");
    clEnqueueNDRangeKernel = (clEnqueueNDRangeKernel_t)GetProcAddress(handle, "clEnqueueNDRangeKernel");
    clEnqueueReadBuffer = (clEnqueueReadBuffer_t)GetProcAddress(handle, "clEnqueueReadBuffer");
    clFinish = (clFinish_t)GetProcAddress(handle, "clFinish");
    clReleaseMemObject = (clReleaseMemObject_t)GetProcAddress(handle, "clReleaseMemObject");

    if (!clGetPlatformIDs || !clGetDeviceIDs || !clCreateContext || !clCreateCommandQueue ||
        !clCreateBuffer || !clCreateProgramWithSource || !clBuildProgram || !clCreateKernel ||
        !clSetKernelArg || !clEnqueueNDRangeKernel || !clEnqueueReadBuffer || !clFinish || !clReleaseMemObject) {
      return;
    }

    cl_platform_id platforms[8] = {};
    cl_uint numPlat = 0;
    if (clGetPlatformIDs(8, platforms, &numPlat) != 0 || numPlat == 0) return;

    for (cl_uint p = 0; p < numPlat; ++p) {
      cl_uint numDev = 0;
      if (clGetDeviceIDs(platforms[p], CL_DEVICE_TYPE_GPU, 1, &device, &numDev) == 0 && numDev > 0) {
        break;
      }
      device = nullptr;
    }
    if (!device) return;

    cl_int err = 0;
    context = clCreateContext(nullptr, 1, &device, nullptr, nullptr, &err);
    if (err != 0 || !context) return;

    queue = clCreateCommandQueue(context, device, 0, &err);
    if (err != 0 || !queue) return;

    available = true;

    const char* src = R"CL(
      #pragma OPENCL EXTENSION cl_khr_fp64 : enable
      __kernel void matmul_colmajor(__global const double* A, __global const double* B, __global double* C,
                                    const uint m, const uint k, const uint n) {
        uint row = get_global_id(0);
        uint col = get_global_id(1);
        if (row < m && col < n) {
          double sum = 0.0;
          for (uint i = 0; i < k; ++i) {
            sum += A[i * m + row] * B[col * k + i];
          }
          C[col * m + row] = sum;
        }
      }
      __kernel void elem_mul(__global const double* A, __global const double* B, __global double* C, const uint count) {
        uint idx = get_global_id(0);
        if (idx < count) {
          C[idx] = A[idx] * B[idx];
        }
      }
    )CL";

    program = clCreateProgramWithSource(context, 1, &src, nullptr, &err);
    if (err == 0 && program) {
      if (clBuildProgram(program, 1, &device, nullptr, nullptr, nullptr) == 0) {
        matmulKernel = clCreateKernel(program, "matmul_colmajor", &err);
        elemMulKernel = clCreateKernel(program, "elem_mul", &err);
        if (matmulKernel && elemMulKernel) {
          kernelsReady = true;
        }
      }
    }
  }
};

OpenClDriver& getOpenClDriver() {
  static OpenClDriver cl;
  cl.ensureInit();
  return cl;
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

bool isOpenClAvailable() {
  return getOpenClDriver().available;
}

bool shouldOffloadToGpu(size_t elements) {
  return g_autoGpuEnabled && (isCudaAvailable() || isOpenClAvailable() || isDgpuAvailable()) && (elements >= 65536);
}

bool parallelMatMul(const double* A, const double* B, double* C, size_t m, size_t k, size_t n) {
  if (!A || !B || !C || m == 0 || k == 0 || n == 0) return false;
  size_t ops = m * k * n;

  // 1. OpenCL GPU Path for large matrices
  if (g_autoGpuEnabled && ops >= 65536) {
    auto& cl = getOpenClDriver();
    if (cl.kernelsReady) {
      cl_int e1 = 0, e2 = 0, e3 = 0;
      cl_mem bufA = cl.clCreateBuffer(cl.context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, m * k * sizeof(double), const_cast<double*>(A), &e1);
      cl_mem bufB = cl.clCreateBuffer(cl.context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, k * n * sizeof(double), const_cast<double*>(B), &e2);
      cl_mem bufC = cl.clCreateBuffer(cl.context, CL_MEM_WRITE_ONLY, m * n * sizeof(double), nullptr, &e3);
      if (e1 == 0 && e2 == 0 && e3 == 0 && bufA && bufB && bufC) {
        cl_uint mu = static_cast<cl_uint>(m), ku = static_cast<cl_uint>(k), nu = static_cast<cl_uint>(n);
        cl.clSetKernelArg(cl.matmulKernel, 0, sizeof(cl_mem), &bufA);
        cl.clSetKernelArg(cl.matmulKernel, 1, sizeof(cl_mem), &bufB);
        cl.clSetKernelArg(cl.matmulKernel, 2, sizeof(cl_mem), &bufC);
        cl.clSetKernelArg(cl.matmulKernel, 3, sizeof(cl_uint), &mu);
        cl.clSetKernelArg(cl.matmulKernel, 4, sizeof(cl_uint), &ku);
        cl.clSetKernelArg(cl.matmulKernel, 5, sizeof(cl_uint), &nu);

        size_t global[2] = {m, n};
        cl_int runErr = cl.clEnqueueNDRangeKernel(cl.queue, cl.matmulKernel, 2, nullptr, global, nullptr, 0, nullptr, nullptr);
        if (runErr == 0) {
          cl.clFinish(cl.queue);
          cl.clEnqueueReadBuffer(cl.queue, bufC, 1, 0, m * n * sizeof(double), C, 0, nullptr, nullptr);
          cl.clReleaseMemObject(bufA);
          cl.clReleaseMemObject(bufB);
          cl.clReleaseMemObject(bufC);
          return true;
        }
      }
      if (bufA) cl.clReleaseMemObject(bufA);
      if (bufB) cl.clReleaseMemObject(bufB);
      if (bufC) cl.clReleaseMemObject(bufC);
    }
  }

  // 2. Multi-threaded CPU fallback
  unsigned int numThreads = std::min<unsigned int>(std::max(1u, std::thread::hardware_concurrency()), static_cast<unsigned int>(n));
  if (numThreads <= 1 || ops < 16384) {
    for (size_t col = 0; col < n; ++col) {
      for (size_t row = 0; row < m; ++row) {
        double sum = 0.0;
        for (size_t i = 0; i < k; ++i) {
          sum += A[i * m + row] * B[col * k + i];
        }
        C[col * m + row] = sum;
      }
    }
    return true;
  }

  std::vector<std::thread> workers;
  workers.reserve(numThreads);
  size_t colsPerThread = (n + numThreads - 1) / numThreads;
  for (unsigned int t = 0; t < numThreads; ++t) {
    size_t cStart = t * colsPerThread;
    size_t cEnd = std::min(n, cStart + colsPerThread);
    if (cStart >= cEnd) break;
    workers.emplace_back([=]() {
      for (size_t col = cStart; col < cEnd; ++col) {
        for (size_t row = 0; row < m; ++row) {
          double sum = 0.0;
          for (size_t i = 0; i < k; ++i) {
            sum += A[i * m + row] * B[col * k + i];
          }
          C[col * m + row] = sum;
        }
      }
    });
  }
  for (auto& w : workers) w.join();
  return true;
}

bool parallelElementwiseMul(const double* A, const double* B, double* C, size_t count) {
  if (!A || !B || !C || count == 0) return false;

  if (g_autoGpuEnabled && count >= 65536) {
    auto& cl = getOpenClDriver();
    if (cl.kernelsReady) {
      cl_int e1 = 0, e2 = 0, e3 = 0;
      cl_mem bufA = cl.clCreateBuffer(cl.context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, count * sizeof(double), const_cast<double*>(A), &e1);
      cl_mem bufB = cl.clCreateBuffer(cl.context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, count * sizeof(double), const_cast<double*>(B), &e2);
      cl_mem bufC = cl.clCreateBuffer(cl.context, CL_MEM_WRITE_ONLY, count * sizeof(double), nullptr, &e3);
      if (e1 == 0 && e2 == 0 && e3 == 0 && bufA && bufB && bufC) {
        cl_uint cnt = static_cast<cl_uint>(count);
        cl.clSetKernelArg(cl.elemMulKernel, 0, sizeof(cl_mem), &bufA);
        cl.clSetKernelArg(cl.elemMulKernel, 1, sizeof(cl_mem), &bufB);
        cl.clSetKernelArg(cl.elemMulKernel, 2, sizeof(cl_mem), &bufC);
        cl.clSetKernelArg(cl.elemMulKernel, 3, sizeof(cl_uint), &cnt);
        size_t global = count;
        if (cl.clEnqueueNDRangeKernel(cl.queue, cl.elemMulKernel, 1, nullptr, &global, nullptr, 0, nullptr, nullptr) == 0) {
          cl.clFinish(cl.queue);
          cl.clEnqueueReadBuffer(cl.queue, bufC, 1, 0, count * sizeof(double), C, 0, nullptr, nullptr);
          cl.clReleaseMemObject(bufA);
          cl.clReleaseMemObject(bufB);
          cl.clReleaseMemObject(bufC);
          return true;
        }
      }
      if (bufA) cl.clReleaseMemObject(bufA);
      if (bufB) cl.clReleaseMemObject(bufB);
      if (bufC) cl.clReleaseMemObject(bufC);
    }
  }

  for (size_t i = 0; i < count; ++i) {
    C[i] = A[i] * B[i];
  }
  return true;
}

double parallelDot(const double* A, const double* B, size_t count) {
  if (!A || !B || count == 0) return 0.0;
  unsigned int numThreads = std::min<unsigned int>(std::max(1u, std::thread::hardware_concurrency()), 8u);
  if (numThreads <= 1 || count < 65536) {
    double sum = 0.0;
    for (size_t i = 0; i < count; ++i) sum += A[i] * B[i];
    return sum;
  }
  std::vector<double> partials(numThreads, 0.0);
  std::vector<std::thread> workers;
  size_t chunk = (count + numThreads - 1) / numThreads;
  for (unsigned int t = 0; t < numThreads; ++t) {
    size_t s = t * chunk;
    size_t e = std::min(count, s + chunk);
    if (s >= e) break;
    workers.emplace_back([=, &partials]() {
      double acc = 0.0;
      for (size_t i = s; i < e; ++i) acc += A[i] * B[i];
      partials[t] = acc;
    });
  }
  for (auto& w : workers) w.join();
  return std::accumulate(partials.begin(), partials.end(), 0.0);
}

DeviceInfo getDeviceInfo() {
  DeviceInfo info;
  info.hasOpenCl = isOpenClAvailable();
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
bool isOpenClAvailable() { return false; }
bool shouldOffloadToGpu(size_t) { return false; }

bool parallelMatMul(const double* A, const double* B, double* C, size_t m, size_t k, size_t n) {
  for (size_t col = 0; col < n; ++col) {
    for (size_t row = 0; row < m; ++row) {
      double sum = 0.0;
      for (size_t i = 0; i < k; ++i) sum += A[i * m + row] * B[col * k + i];
      C[col * m + row] = sum;
    }
  }
  return true;
}

bool parallelElementwiseMul(const double* A, const double* B, double* C, size_t count) {
  for (size_t i = 0; i < count; ++i) C[i] = A[i] * B[i];
  return true;
}

double parallelDot(const double* A, const double* B, size_t count) {
  double sum = 0.0;
  for (size_t i = 0; i < count; ++i) sum += A[i] * B[i];
  return sum;
}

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
