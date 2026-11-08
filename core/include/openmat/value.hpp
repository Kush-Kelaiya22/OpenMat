#pragma once
#include "openmat/array.hpp"
#include <string>
#include <vector>
#include <map>

namespace openmat {

class Value {
public:
  Value() : array_(Array()) {}
  Value(const Array& arr) : array_(arr) {}
  Value(double val) : array_(Array(val)) {}
  Value(std::string_view str) : array_(Array(str)) {}

  const Array& asArray() const { return array_; }
  Array& asArray() { return array_; }

  Dims dims() const { return array_.dims(); }
  size_t numel() const { return array_.numel(); }
  bool isScalar() const { return array_.isScalar(); }
  bool isVector() const { return array_.dims().isVector(); }
  bool isEmpty() const { return array_.isEmpty(); }
  double toDouble() const { return array_.getScalar(0); }
  ClassID classId() const { return array_.classId(); }
  backend::DeviceType device() const { return array_.device(); }

  // Matrix multiplication (Eigen-powered on CPU, cuBLAS on GPU)
  static Value mtimes(const Value& a, const Value& b);

  // Elementwise binary arithmetic (+, -, .*, ./)
  static Value plus(const Value& a, const Value& b);
  static Value minus(const Value& a, const Value& b);
  static Value times(const Value& a, const Value& b);   // .*
  static Value rdivide(const Value& a, const Value& b); // ./
  static Value power(const Value& a, const Value& b);   // .^

  // Linear algebra decompositions
  static Value inv(const Value& a);
  static double det(const Value& a);
  static size_t rank(const Value& a);
  static Value solve(const Value& A, const Value& B); // A \ B

  // Unary math functions
  static Value sin(const Value& a);
  static Value cos(const Value& a);
  static Value tan(const Value& a);
  static Value exp(const Value& a);
  static Value log(const Value& a);
  static Value sqrt(const Value& a);
  static Value abs(const Value& a);

  // Reductions
  static Value sum(const Value& a);
  static Value mean(const Value& a);
  static Value min(const Value& a);
  static Value max(const Value& a);

  // Formatted output
  std::string formatMatlab(std::string_view varName = "", FormatPrecision precision = FormatPrecision::Short) const {
    return array_.formatMatlab(varName, precision);
  }

private:
  Array array_;
};

} // namespace openmat
