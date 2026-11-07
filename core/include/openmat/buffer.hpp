#pragma once
#include "openmat/backend.hpp"
#include <memory>
#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace openmat {

class Buffer {
public:
  Buffer(size_t sizeBytes, backend::DeviceType device = backend::DeviceType::CPU)
      : sizeBytes_(sizeBytes), device_(device), data_(nullptr) {
    if (sizeBytes_ > 0) {
      data_ = backend::allocateMemory(sizeBytes_, device_);
      if (!data_) {
        throw std::bad_alloc();
      }
      if (device_ == backend::DeviceType::CPU) {
        std::memset(data_, 0, sizeBytes_);
      }
    }
  }

  ~Buffer() {
    if (data_) {
      backend::freeMemory(data_, device_);
      data_ = nullptr;
    }
  }

  // Non-copyable directly; use clone() or std::shared_ptr
  Buffer(const Buffer&) = delete;
  Buffer& operator=(const Buffer&) = delete;

  Buffer(Buffer&& other) noexcept
      : sizeBytes_(other.sizeBytes_), device_(other.device_), data_(other.data_) {
    other.data_ = nullptr;
    other.sizeBytes_ = 0;
  }

  Buffer& operator=(Buffer&& other) noexcept {
    if (this != &other) {
      if (data_) backend::freeMemory(data_, device_);
      sizeBytes_ = other.sizeBytes_;
      device_ = other.device_;
      data_ = other.data_;
      other.data_ = nullptr;
      other.sizeBytes_ = 0;
    }
    return *this;
  }

  void* data() { return data_; }
  const void* data() const { return data_; }

  size_t sizeBytes() const { return sizeBytes_; }
  backend::DeviceType device() const { return device_; }

  // Deep clone to host or specified device
  std::shared_ptr<Buffer> clone(backend::DeviceType targetDevice = backend::DeviceType::CPU) const {
    auto newBuf = std::make_shared<Buffer>(sizeBytes_, targetDevice);
    if (sizeBytes_ > 0 && data_) {
      backend::copyMemory(newBuf->data(), data_, sizeBytes_, targetDevice, device_);
    }
    return newBuf;
  }

private:
  size_t sizeBytes_ = 0;
  backend::DeviceType device_ = backend::DeviceType::CPU;
  void* data_ = nullptr;
};

using BufferPtr = std::shared_ptr<Buffer>;

} // namespace openmat
