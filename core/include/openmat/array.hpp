#pragma once
#include "openmat/types.hpp"
#include "openmat/buffer.hpp"
#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <iostream>
#include <iomanip>
#include <sstream>

namespace openmat {

class Array {
public:
  // Default empty 0x0 double array
  Array();

  // Create array with shape and class
  Array(Dims dims, ClassID classId = ClassID::Double, backend::DeviceType device = backend::DeviceType::CPU);

  // Scalar double convenience constructor
  explicit Array(double val);

  // String / char array constructor
  explicit Array(std::string_view str);

  // Dimensions & metadata
  const Dims& dims() const { return dims_; }
  size_t rows() const { return dims_.rows(); }
  size_t cols() const { return dims_.cols(); }
  size_t numel() const { return dims_.numel(); }
  ClassID classId() const { return classId_; }
  bool isComplex() const { return isComplex_; }
  backend::DeviceType device() const { return buffer_ ? buffer_->device() : backend::DeviceType::CPU; }
  bool isScalar() const { return dims_.isScalar(); }
  bool isEmpty() const { return dims_.isEmpty(); }

  // Buffer access (const)
  const void* rawData() const { return buffer_ ? buffer_->data() : nullptr; }
  const double* dataDouble() const { return reinterpret_cast<const double*>(rawData()); }

  // Mutable buffer access with Copy-on-Write
  void* mutableRawData();
  double* mutableDataDouble();

  // Element access by linear index (0-based)
  double getScalar(size_t linearIndex = 0) const;
  void setScalar(size_t linearIndex, double value);

  // 2D element access (0-based, column-major: idx = row + col * rows)
  double get(size_t row, size_t col) const {
    if (row >= rows() || col >= cols()) {
      throw std::out_of_range("Index exceeds array dimensions");
    }
    return getScalar(row + col * rows());
  }

  void set(size_t row, size_t col, double value) {
    if (row >= rows() || col >= cols()) {
      throw std::out_of_range("Index exceeds array dimensions");
    }
    setScalar(row + col * rows(), value);
  }

  // Common MATLAB array constructors
  static Array zeros(Dims dims, ClassID classId = ClassID::Double);
  static Array ones(Dims dims, ClassID classId = ClassID::Double);
  static Array eye(size_t n, size_t m = 0, ClassID classId = ClassID::Double);
  static Array rand(Dims dims);
  static Array randn(Dims dims);
  static Array linspace(double d1, double d2, size_t n = 100);
  static Array colon(double start, double step, double stop);

  // Reshape and Transpose
  Array reshape(Dims newDims) const;
  Array transpose() const;

  // GPU transfers (matching MATLAB gpuArray and gather)
  Array toGpu() const;
  Array toCpu() const;

  // Formatted string representation matching MATLAB console output
  std::string formatMatlab(std::string_view varName = "", FormatPrecision precision = FormatPrecision::Short) const;

private:
  void ensureUnique();

  Dims dims_;
  ClassID classId_ = ClassID::Double;
  bool isComplex_ = false;
  BufferPtr buffer_;
};

} // namespace openmat
