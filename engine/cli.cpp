// Command-line engine: one JSON request per input line, JSON replies one per output line.
// Used by the desktop app and by tools/selfplay.js through engine/node_engine.js.
#include <iostream>
#include <string>
#include "ctu_engine.h"

int main() {
  std::ios::sync_with_stdio(false);
  std::string line;
  while (std::getline(std::cin, line)) {
    if (line.empty()) continue;
    ctu::handle(line, [](const std::string& s) { std::cout << s << '\n' << std::flush; });
  }
}
