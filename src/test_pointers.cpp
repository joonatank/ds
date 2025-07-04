#include <iostream>

int main() {
  auto memory = ::operator new(sizeof(long) * 1);
  auto ptr = static_cast<long *>(memory);
  *ptr = 5;
  std::cout << "pointer val: " << *ptr << std::endl;
  ::operator delete(ptr);
  std::cout << "random or segfault here: " << *ptr << std::endl;
}
