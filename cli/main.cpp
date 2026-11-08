#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include "openmat/session.hpp"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"

void printBanner() {
  std::cout << "===============================================================\n"
            << " OpenMat " << openmat::version() << " - High-Performance Numerical Computing\n"
            << " " << openmat::backend::getDeviceDescription() << "\n"
            << " Type 'help', 'whos', or 'exit' to quit.\n"
            << "===============================================================\n\n";
}

int runScript(openmat::Session& session, const std::string& filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open script file '" << filename << "'\n";
    return 1;
  }
  std::string line;
  while (std::getline(file, line)) {
    auto res = session.eval(line);
    if (!res.ok) {
      std::cerr << res.output;
      return 1;
    }
    if (!res.suppressed && !res.output.empty()) {
      std::cout << res.output;
    }
  }
  return 0;
}

int main(int argc, char** argv) {
  openmat::Session session;

  if (argc >= 3 && (std::string(argv[1]) == "-r" || std::string(argv[1]) == "-e")) {
    auto res = session.eval(argv[2]);
    (res.ok ? std::cout : std::cerr) << res.output;
    return res.ok ? 0 : 1;
  }

  if (argc >= 2 && argv[1][0] != '-') {
    return runScript(session, argv[1]);
  }

  printBanner();

  std::string line;
  while (true) {
    std::cout << ">> ";
    if (!std::getline(std::cin, line)) break;
    if (line == "exit" || line == "quit") break;

    auto res = session.eval(line);
    if (!res.output.empty()) {
      (res.ok ? std::cout : std::cerr) << res.output;
    }
  }

  return 0;
}
