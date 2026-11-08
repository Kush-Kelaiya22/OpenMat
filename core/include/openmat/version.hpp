#pragma once
#include <string_view>

namespace openmat {

constexpr int VERSION_MAJOR = 1;
constexpr int VERSION_MINOR = 0;
constexpr int VERSION_PATCH = 0;
constexpr std::string_view VERSION_STRING = "1.0.0";

inline std::string_view version() {
  return VERSION_STRING;
}

} // namespace openmat
