#include <iostream>

#include "pspstudio/version.hpp"

int main() {
  std::cout << "psp-studio-cli " << pspstudio::version_string() << '\n';
  return 0;
}
