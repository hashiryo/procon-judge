// lib.cpp の mod_kth_root を NeoLibrary の kth_root_mod に替えたもの (引数の順が k, y, p)。
#include <iostream>
#include "neo/algo/compute/nt/kth_root_mod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 int T;
 in >> T;
 while(T--) {
  long long p, a;
  unsigned long long k;
  in >> p >> k >> a;
  out << kth_root_mod(k, a, p) << '\n';
 }
 return 0;
}
