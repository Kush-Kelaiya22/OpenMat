#include "openmat/array.hpp"
#include <random>
#include <cmath>

namespace openmat {

Array::Array() : dims_(0, 0), classId_(ClassID::Double), isComplex_(false), buffer_(nullptr) {}

Array::Array(Dims dims, ClassID classId, backend::DeviceType device)
    : dims_(dims), classId_(classId), isComplex_(false) {
  size_t bytes = dims_.numel() * elementSize(classId_);
  buffer_ = std::make_shared<Buffer>(bytes, device);
}

Array::Array(double val) : dims_(1, 1), classId_(ClassID::Double), isComplex_(false) {
  buffer_ = std::make_shared<Buffer>(sizeof(double), backend::DeviceType::CPU);
  *reinterpret_cast<double*>(buffer_->data()) = val;
}

Array::Array(std::string_view str)
    : dims_(1, str.size()), classId_(ClassID::Char), isComplex_(false) {
  buffer_ = std::make_shared<Buffer>(str.size(), backend::DeviceType::CPU);
  if (!str.empty()) {
    std::memcpy(buffer_->data(), str.data(), str.size());
  }
}

void Array::ensureUnique() {
  if (!buffer_) {
    size_t bytes = dims_.numel() * elementSize(classId_);
    buffer_ = std::make_shared<Buffer>(bytes, backend::DeviceType::CPU);
    return;
  }
  if (buffer_.use_count() > 1) {
    // Copy-on-Write: duplicate buffer
    buffer_ = buffer_->clone(buffer_->device());
  }
}

void* Array::mutableRawData() {
  ensureUnique();
  return buffer_ ? buffer_->data() : nullptr;
}

double* Array::mutableDataDouble() {
  return reinterpret_cast<double*>(mutableRawData());
}

double Array::getScalar(size_t linearIndex) const {
  if (linearIndex >= numel()) {
    throw std::out_of_range("Index exceeds array bounds");
  }
  if (!buffer_ || !buffer_->data()) return 0.0;

  switch (classId_) {
    case ClassID::Double:
      return reinterpret_cast<const double*>(buffer_->data())[linearIndex];
    case ClassID::Single:
      return static_cast<double>(reinterpret_cast<const float*>(buffer_->data())[linearIndex]);
    case ClassID::Int32:
      return static_cast<double>(reinterpret_cast<const int32_t*>(buffer_->data())[linearIndex]);
    case ClassID::Logical:
    case ClassID::UInt8:
      return static_cast<double>(reinterpret_cast<const uint8_t*>(buffer_->data())[linearIndex]);
    default:
      return 0.0;
  }
}

void Array::setScalar(size_t linearIndex, double value) {
  if (linearIndex >= numel()) {
    throw std::out_of_range("Index exceeds array bounds");
  }
  ensureUnique();

  switch (classId_) {
    case ClassID::Double:
      reinterpret_cast<double*>(buffer_->data())[linearIndex] = value;
      break;
    case ClassID::Single:
      reinterpret_cast<float*>(buffer_->data())[linearIndex] = static_cast<float>(value);
      break;
    case ClassID::Int32:
      reinterpret_cast<int32_t*>(buffer_->data())[linearIndex] = static_cast<int32_t>(std::round(value));
      break;
    case ClassID::Logical:
      reinterpret_cast<uint8_t*>(buffer_->data())[linearIndex] = (value != 0.0 ? 1 : 0);
      break;
    default:
      break;
  }
}

Array Array::zeros(Dims dims, ClassID classId) {
  return Array(dims, classId, backend::DeviceType::CPU);
}

Array Array::ones(Dims dims, ClassID classId) {
  Array a(dims, classId, backend::DeviceType::CPU);
  double* d = a.mutableDataDouble();
  for (size_t i = 0; i < a.numel(); ++i) {
    d[i] = 1.0;
  }
  return a;
}

Array Array::eye(size_t n, size_t m, ClassID classId) {
  if (m == 0) m = n;
  Array a(Dims(n, m), classId, backend::DeviceType::CPU);
  size_t k = std::min(n, m);
  for (size_t i = 0; i < k; ++i) {
    a.set(i, i, 1.0);
  }
  return a;
}

Array Array::rand(Dims dims) {
  Array a(dims, ClassID::Double);
  static thread_local std::mt19937_64 rng(1337);
  std::uniform_real_distribution<double> dist(0.0, 1.0);
  double* ptr = a.mutableDataDouble();
  for (size_t i = 0; i < a.numel(); ++i) {
    ptr[i] = dist(rng);
  }
  return a;
}

Array Array::randn(Dims dims) {
  Array a(dims, ClassID::Double);
  static thread_local std::mt19937_64 rng(42);
  std::normal_distribution<double> dist(0.0, 1.0);
  double* ptr = a.mutableDataDouble();
  for (size_t i = 0; i < a.numel(); ++i) {
    ptr[i] = dist(rng);
  }
  return a;
}

Array Array::linspace(double d1, double d2, size_t n) {
  if (n == 0) return Array::zeros(Dims(1, 0));
  if (n == 1) return Array(d2);

  Array a(Dims(1, n), ClassID::Double);
  double* ptr = a.mutableDataDouble();
  double step = (d2 - d1) / static_cast<double>(n - 1);
  for (size_t i = 0; i < n; ++i) {
    ptr[i] = d1 + i * step;
  }
  ptr[n - 1] = d2; // ensure exact endpoint
  return a;
}

Array Array::colon(double start, double step, double stop) {
  if ((step > 0 && start > stop) || (step < 0 && start < stop) || step == 0.0) {
    return Array::zeros(Dims(1, 0));
  }
  size_t n = static_cast<size_t>(std::floor((stop - start) / step)) + 1;
  Array a(Dims(1, n), ClassID::Double);
  double* ptr = a.mutableDataDouble();
  for (size_t i = 0; i < n; ++i) {
    ptr[i] = start + i * step;
  }
  return a;
}

Array Array::reshape(Dims newDims) const {
  if (newDims.numel() != numel()) {
    throw std::runtime_error("To RESHAPE the number of elements must not change.");
  }
  Array result = *this; // shallow copy shares buffer
  result.dims_ = newDims;
  return result;
}

Array Array::transpose() const {
  if (dims_.ndims() != 2) {
    throw std::runtime_error("Transpose is only defined for 2D matrices.");
  }
  Array result(Dims(cols(), rows()), classId_);
  for (size_t r = 0; r < rows(); ++r) {
    for (size_t c = 0; c < cols(); ++c) {
      result.set(c, r, get(r, c));
    }
  }
  return result;
}

Array Array::toGpu() const {
  if (!backend::isCudaAvailable()) {
    return *this;
  }
  if (device() == backend::DeviceType::CUDA) {
    return *this;
  }
  Array result(dims_, classId_, backend::DeviceType::CUDA);
  backend::copyMemory(result.mutableRawData(), rawData(), numel() * elementSize(classId_),
                      backend::DeviceType::CUDA, backend::DeviceType::CPU);
  return result;
}

Array Array::toCpu() const {
  if (device() == backend::DeviceType::CPU) {
    return *this;
  }
  Array result(dims_, classId_, backend::DeviceType::CPU);
  backend::copyMemory(result.mutableRawData(), rawData(), numel() * elementSize(classId_),
                      backend::DeviceType::CPU, backend::DeviceType::CUDA);
  return result;
}

std::string Array::formatMatlab(std::string_view varName, FormatPrecision precision) const {
  std::ostringstream ss;
  if (!varName.empty()) {
    ss << varName << " =\n\n";
  }

  if (isEmpty()) {
    ss << "  []\n";
    return ss.str();
  }

  if (classId_ == ClassID::Char && dims_.ndims() == 2 && rows() == 1) {
    ss << "    '";
    const char* str = reinterpret_cast<const char*>(rawData());
    for (size_t i = 0; i < cols(); ++i) ss << str[i];
    ss << "'\n";
    return ss.str();
  }

  int precDigits = (precision == FormatPrecision::Long ? 15 : 4);

  auto formatNumber = [precDigits, precision](double val) -> std::string {
    if (std::isnan(val)) return "NaN";
    if (std::isinf(val)) return val > 0 ? "Inf" : "-Inf";

    std::ostringstream numStr;
    if (std::abs(val) > 0.0 && (std::abs(val) >= 1e6 || std::abs(val) < 1e-3)) {
      numStr << std::scientific << std::setprecision(precDigits) << val;
    } else {
      numStr << std::fixed << std::setprecision(precision == FormatPrecision::Long ? 15 : 4) << val;
    }
    return numStr.str();
  };

  if (isScalar()) {
    ss << "    " << formatNumber(getScalar(0)) << "\n";
    return ss.str();
  }

  if (dims_.ndims() == 2) {
    size_t R = rows();
    size_t C = cols();

    // Print in column blocks if matrix has more than 10 columns
    size_t blockColCount = (precision == FormatPrecision::Long ? 5 : 8);
    for (size_t colStart = 0; colStart < C; colStart += blockColCount) {
      size_t colEnd = std::min(C, colStart + blockColCount);
      if (C > blockColCount) {
        ss << "  Columns " << (colStart + 1) << " through " << colEnd << ":\n\n";
      }

      // Compute column widths for alignment
      std::vector<size_t> colWidths(colEnd - colStart, 0);
      std::vector<std::vector<std::string>> cellStrings(R, std::vector<std::string>(colEnd - colStart));

      for (size_t r = 0; r < R; ++r) {
        for (size_t c = colStart; c < colEnd; ++c) {
          std::string formatted = formatNumber(get(r, c));
          cellStrings[r][c - colStart] = formatted;
          colWidths[c - colStart] = std::max(colWidths[c - colStart], formatted.size());
        }
      }

      for (size_t r = 0; r < R; ++r) {
        ss << "   ";
        for (size_t c = colStart; c < colEnd; ++c) {
          size_t cIdx = c - colStart;
          ss << "  " << std::right << std::setw(colWidths[cIdx]) << cellStrings[r][cIdx];
        }
        ss << "\n";
      }
      ss << "\n";
    }
  } else {
    ss << "  [" << dims_.toString() << " " << className(classId_) << " array]\n";
  }

  return ss.str();
}

} // namespace openmat
