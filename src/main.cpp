
#include <iostream>
#include "header.hpp"
#include "module/module.hpp"

int main() {
   std::cout << "Hello, CMake + VS Code!" << std::endl;

   Module module;
   module.doSomething();
   return 0;
}
