#pragma once
#include <string_view>

namespace openmat {

constexpr std::string_view VERSION_STRING = "0.1.0-alpha";

inline std::string_view version() {
  return VERSION_STRING;
}

} // namespace openmat
