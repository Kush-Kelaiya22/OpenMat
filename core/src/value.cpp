#include "openmat/value.hpp"
#include "openmat/backend.hpp"
#include <Eigen/Dense>
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace openmat {

namespace {

template <typename Fn>
Value broadcastElementwise(const Value& a, const Value& b, Fn op, const char* errMsg) {
  if (a.isScalar()) {
    double s = a.toDouble();
    Array res(b.dims(), ClassID::Double);
    for (size_t i = 0; i < b.numel(); ++i) {
      res.setScalar(i, op(s, b.asArray().getScalar(i)));
    }
    return Value(res);
  }
  if (b.isScalar()) {
    double s = b.toDouble();
    Array res(a.dims(), ClassID::Double);
    for (size_t i = 0; i < a.numel(); ++i) {
      res.setScalar(i, op(a.asArray().getScalar(i), s));
    }
    return Value(res);
  }
  if (a.dims() == b.dims()) {
    Array res(a.dims(), ClassID::Double);
    for (size_t i = 0; i < a.numel(); ++i) {
      res.setScalar(i, op(a.asArray().getScalar(i), b.asArray().getScalar(i)));
    }
    return Value(res);
  }

  // MATLAB R2016b+ Implicit Expansion for 2-D matrices/vectors
  size_t rA = a.dims().rows(), cA = a.dims().cols();
  size_t rB = b.dims().rows(), cB = b.dims().cols();
  bool rowsCompat = (rA == rB || rA == 1 || rB == 1);
  bool colsCompat = (cA == cB || cA == 1 || cB == 1);
  if (!rowsCompat || !colsCompat) {
    throw std::runtime_error(errMsg);
  }

  size_t rOut = std::max(rA, rB);
  size_t cOut = std::max(cA, cB);
  Array res(Dims(rOut, cOut), ClassID::Double);
  for (size_t c = 0; c < cOut; ++c) {
    size_t ca = (cA == 1) ? 0 : c;
    size_t cb = (cB == 1) ? 0 : c;
    for (size_t r = 0; r < rOut; ++r) {
      size_t ra = (rA == 1) ? 0 : r;
      size_t rb = (rB == 1) ? 0 : r;
      res.set(r, c, op(a.asArray().get(ra, ca), b.asArray().get(rb, cb)));
    }
  }
  return Value(res);
}

} // namespace

Value Value::mtimes(const Value& a, const Value& b) {
  // Scalar multiplication cases
  if (a.isScalar()) {
    double s = a.toDouble();
    Array res(b.dims(), ClassID::Double);
    for (size_t i = 0; i < b.numel(); ++i) {
      res.setScalar(i, b.asArray().getScalar(i) * s);
    }
    return Value(res);
  }
  if (b.isScalar()) {
    double s = b.toDouble();
    Array res(a.dims(), ClassID::Double);
    for (size_t i = 0; i < a.numel(); ++i) {
      res.setScalar(i, a.asArray().getScalar(i) * s);
    }
    return Value(res);
  }

  // Matrix multiplication: A [m x k] * B [k x n] -> [m x n]
  if (a.dims().cols() != b.dims().rows()) {
    throw std::runtime_error("Incorrect dimensions for matrix multiplication. Check that the number of columns in the first matrix matches the number of rows in the second matrix.");
  }

  size_t m = a.dims().rows();
  size_t k = a.dims().cols();
  size_t n = b.dims().cols();

  Array result(Dims(m, n), ClassID::Double);
  if (m * k * n >= 65536 && backend::isAutoGpuEnabled()) {
    if (backend::parallelMatMul(a.asArray().dataDouble(), b.asArray().dataDouble(),
                                result.mutableDataDouble(), m, k, n)) {
      return Value(result);
    }
  }

  // Zero-copy Eigen Map (Eigen and MATLAB both use column-major layout!)
  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matA(a.asArray().dataDouble(), m, k);
  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matB(b.asArray().dataDouble(), k, n);
  Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matRes(result.mutableDataDouble(), m, n);

  matRes = matA * matB;
  return Value(result);
}

Value Value::plus(const Value& a, const Value& b) {
  return broadcastElementwise(a, b, [](double x, double y) { return x + y; },
                              "Matrix dimensions must agree for addition.");
}

Value Value::minus(const Value& a, const Value& b) {
  return broadcastElementwise(a, b, [](double x, double y) { return x - y; },
                              "Matrix dimensions must agree for subtraction.");
}

Value Value::times(const Value& a, const Value& b) {
  if (a.isScalar() || b.isScalar()) return mtimes(a, b);
  if (a.dims() == b.dims() && a.numel() >= 65536 && backend::isAutoGpuEnabled()) {
    Array res(a.dims(), ClassID::Double);
    if (backend::parallelElementwiseMul(a.asArray().dataDouble(), b.asArray().dataDouble(),
                                        res.mutableDataDouble(), a.numel())) {
      return Value(res);
    }
  }
  return broadcastElementwise(a, b, [](double x, double y) { return x * y; },
                              "Matrix dimensions must agree for .* elementwise multiplication.");
}

Value Value::rdivide(const Value& a, const Value& b) {
  return broadcastElementwise(a, b, [](double x, double y) { return x / y; },
                              "Matrix dimensions must agree for ./ elementwise division.");
}

Value Value::power(const Value& a, const Value& b) {
  if (b.isScalar()) {
    double p = b.toDouble();
    Array res(a.dims(), ClassID::Double);
    for (size_t i = 0; i < a.numel(); ++i) {
      res.setScalar(i, std::pow(a.asArray().getScalar(i), p));
    }
    return Value(res);
  }
  if (a.dims() != b.dims()) {
    throw std::runtime_error("Matrix dimensions must agree for .^ power.");
  }
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::pow(a.asArray().getScalar(i), b.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::inv(const Value& a) {
  if (!a.dims().isSquare()) {
    throw std::runtime_error("Matrix must be square to invert.");
  }
  size_t n = a.dims().rows();
  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matA(a.asArray().dataDouble(), n, n);

  Array res(Dims(n, n), ClassID::Double);
  Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matRes(res.mutableDataDouble(), n, n);

  matRes = matA.inverse();
  return Value(res);
}

double Value::det(const Value& a) {
  if (!a.dims().isSquare()) {
    throw std::runtime_error("Matrix must be square to compute determinant.");
  }
  size_t n = a.dims().rows();
  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matA(a.asArray().dataDouble(), n, n);
  return matA.determinant();
}

size_t Value::rank(const Value& a) {
  size_t m = a.dims().rows();
  size_t n = a.dims().cols();
  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matA(a.asArray().dataDouble(), m, n);
  return matA.colPivHouseholderQr().rank();
}

Value Value::solve(const Value& A, const Value& B) {
  if (A.dims().rows() != B.dims().rows()) {
    throw std::runtime_error("Matrix dimensions must agree for linear solve A \\ B.");
  }
  size_t m = A.dims().rows();
  size_t k = A.dims().cols();
  size_t n = B.dims().cols();

  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matA(A.asArray().dataDouble(), m, k);
  Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matB(B.asArray().dataDouble(), m, n);

  Array res(Dims(k, n), ClassID::Double);
  Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>>
      matRes(res.mutableDataDouble(), k, n);

  matRes = matA.colPivHouseholderQr().solve(matB);
  return Value(res);
}

Value Value::sin(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::sin(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::cos(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::cos(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::tan(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::tan(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::exp(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::exp(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::log(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::log(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::sqrt(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::sqrt(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::abs(const Value& a) {
  Array res(a.dims(), ClassID::Double);
  for (size_t i = 0; i < a.numel(); ++i) {
    res.setScalar(i, std::abs(a.asArray().getScalar(i)));
  }
  return Value(res);
}

Value Value::sum(const Value& a) {
  if (a.isEmpty()) return Value(0.0);
  if (a.isVector()) {
    double total = 0.0;
    for (size_t i = 0; i < a.numel(); ++i) total += a.asArray().getScalar(i);
    return Value(total);
  }
  // For matrices, MATLAB sums along columns: [1 x cols]
  Array res(Dims(1, a.dims().cols()), ClassID::Double);
  for (size_t c = 0; c < a.dims().cols(); ++c) {
    double s = 0.0;
    for (size_t r = 0; r < a.dims().rows(); ++r) {
      s += a.asArray().get(r, c);
    }
    res.setScalar(c, s);
  }
  return Value(res);
}

Value Value::mean(const Value& a) {
  if (a.isEmpty()) return Value(0.0);
  if (a.isVector()) {
    Value s = sum(a);
    return Value(s.toDouble() / static_cast<double>(a.numel()));
  }
  Value s = sum(a);
  double m = static_cast<double>(a.dims().rows());
  for (size_t c = 0; c < s.asArray().cols(); ++c) {
    s.asArray().setScalar(c, s.asArray().getScalar(c) / m);
  }
  return s;
}

Value Value::min(const Value& a) {
  if (a.isEmpty()) return Value(0.0);
  if (a.isVector()) {
    double m = a.asArray().getScalar(0);
    for (size_t i = 1; i < a.numel(); ++i) {
      m = std::min(m, a.asArray().getScalar(i));
    }
    return Value(m);
  }
  Array res(Dims(1, a.dims().cols()), ClassID::Double);
  for (size_t c = 0; c < a.dims().cols(); ++c) {
    double m = a.asArray().get(0, c);
    for (size_t r = 1; r < a.dims().rows(); ++r) {
      m = std::min(m, a.asArray().get(r, c));
    }
    res.setScalar(c, m);
  }
  return Value(res);
}

Value Value::max(const Value& a) {
  if (a.isEmpty()) return Value(0.0);
  if (a.isVector()) {
    double m = a.asArray().getScalar(0);
    for (size_t i = 1; i < a.numel(); ++i) {
      m = std::max(m, a.asArray().getScalar(i));
    }
    return Value(m);
  }
  Array res(Dims(1, a.dims().cols()), ClassID::Double);
  for (size_t c = 0; c < a.dims().cols(); ++c) {
    double m = a.asArray().get(0, c);
    for (size_t r = 1; r < a.dims().rows(); ++r) {
      m = std::max(m, a.asArray().get(r, c));
    }
    res.setScalar(c, m);
  }
  return Value(res);
}

} // namespace openmat
