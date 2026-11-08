#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>
#include <string_view>
#include <complex>
#include <initializer_list>
#include <numeric>
#include <stdexcept>

namespace openmat {

enum class ClassID : uint8_t {
  Unknown = 0,
  Double,
  Single,
  Int8,
  UInt8,
  Int16,
  UInt16,
  Int32,
  UInt32,
  Int64,
  UInt64,
  Logical,
  Char,
  Cell,
  Struct,
  FunctionHandle,
  String
};

enum class FormatPrecision {
  Short, // 4-5 digits
  Long   // 15 digits (high precision)
};

inline std::string_view className(ClassID id) {
  switch (id) {
    case ClassID::Double: return "double";
    case ClassID::Single: return "single";
    case ClassID::Int8: return "int8";
    case ClassID::UInt8: return "uint8";
    case ClassID::Int16: return "int16";
    case ClassID::UInt16: return "uint16";
    case ClassID::Int32: return "int32";
    case ClassID::UInt32: return "uint32";
    case ClassID::Int64: return "int64";
    case ClassID::UInt64: return "uint64";
    case ClassID::Logical: return "logical";
    case ClassID::Char: return "char";
    case ClassID::Cell: return "cell";
    case ClassID::Struct: return "struct";
    case ClassID::FunctionHandle: return "function_handle";
    case ClassID::String: return "string";
    default: return "unknown";
  }
}

inline size_t elementSize(ClassID id) {
  switch (id) {
    case ClassID::Double: return sizeof(double);
    case ClassID::Single: return sizeof(float);
    case ClassID::Int8:
    case ClassID::UInt8:
    case ClassID::Logical:
    case ClassID::Char: return 1;
    case ClassID::Int16:
    case ClassID::UInt16: return 2;
    case ClassID::Int32:
    case ClassID::UInt32: return 4;
    case ClassID::Int64:
    case ClassID::UInt64: return 8;
    default: return sizeof(void*);
  }
}

// MATLAB N-Dimensional dimensions container.
// In MATLAB, every array has at least 2 dimensions, e.g. [1, 1] for scalars.
// Trailing singletons past dimension 2 are stripped: [3, 4, 1, 1] -> [3, 4].
class Dims {
public:
  Dims() : dims_{0, 0} {}

  Dims(size_t rows, size_t cols) : dims_{rows, cols} {
    normalize();
  }

  Dims(std::initializer_list<size_t> list) : dims_(list) {
    normalize();
  }

  explicit Dims(const std::vector<size_t>& vec) : dims_(vec) {
    normalize();
  }

  size_t ndims() const {
    return dims_.size();
  }

  size_t operator[](size_t i) const {
    return i < dims_.size() ? dims_[i] : 1;
  }

  size_t rows() const { return (*this)[0]; }
  size_t cols() const { return (*this)[1]; }

  size_t numel() const {
    if (dims_.empty()) return 0;
    size_t total = 1;
    for (size_t d : dims_) total *= d;
    return total;
  }

  bool isScalar() const {
    return numel() == 1;
  }

  bool isVector() const {
    return ndims() == 2 && (rows() == 1 || cols() == 1);
  }

  bool isRowVector() const {
    return ndims() == 2 && rows() == 1;
  }

  bool isColumnVector() const {
    return ndims() == 2 && cols() == 1;
  }

  bool isMatrix() const {
    return ndims() == 2;
  }

  bool isSquare() const {
    return isMatrix() && rows() == cols();
  }

  bool isEmpty() const {
    return numel() == 0;
  }

  const std::vector<size_t>& data() const { return dims_; }

  bool operator==(const Dims& other) const {
    return dims_ == other.dims_;
  }

  bool operator!=(const Dims& other) const {
    return !(*this == other);
  }

  // Format as MATLAB size string: e.g. "3x4" or "2x3x4"
  std::string toString() const {
    std::string s;
    for (size_t i = 0; i < dims_.size(); ++i) {
      if (i > 0) s += "x";
      s += std::to_string(dims_[i]);
    }
    return s;
  }

  // Compute linear index from column-major N-D subscripts (0-based)
  size_t subToInd(const std::vector<size_t>& subs) const {
    if (subs.empty()) return 0;
    size_t index = 0;
    size_t multiplier = 1;
    for (size_t i = 0; i < subs.size(); ++i) {
      if (i < dims_.size() && subs[i] >= dims_[i]) {
        throw std::out_of_range("Index out of bounds");
      }
      index += subs[i] * multiplier;
      if (i < dims_.size()) multiplier *= dims_[i];
    }
    return index;
  }

  // Convert linear index (0-based) to subscripts
  std::vector<size_t> indToSub(size_t linearIndex) const {
    std::vector<size_t> subs(dims_.size(), 0);
    size_t remaining = linearIndex;
    for (size_t i = 0; i < dims_.size(); ++i) {
      subs[i] = remaining % dims_[i];
      remaining /= dims_[i];
    }
    return subs;
  }

private:
  void normalize() {
    if (dims_.empty()) {
      dims_ = {0, 0};
      return;
    }
    while (dims_.size() < 2) {
      dims_.push_back(1);
    }
    // Trim trailing singletons past 2D
    while (dims_.size() > 2 && dims_.back() == 1) {
      dims_.pop_back();
    }
  }

  std::vector<size_t> dims_;
};

} // namespace openmat
