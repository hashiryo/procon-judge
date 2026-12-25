// lib.cpp の is_prime を NeoLibrary の is_prime に替えたもの。
#include <iostream>
#include "neo/base/core/nt/is_prime.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 while(n--) {
  long long x;
  in >> x;
  out << x << " " << is_prime(x) << '\n';
 }
 return 0;
}
