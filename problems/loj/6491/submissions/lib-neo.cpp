#include <iostream>
#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 uint64_t n, m;
 in >> n >> m;
 auto gsum= [&](uint64_t x) {
  uint64_t ret= 1;
  for(uint64_t e= n;; x*= x) {
   if(e & 1) ret*= x;
   if(!(e>>= 1)) break;
  }
  return ret;
 };
 DirichletSeries<uint64_t> g(m, gsum);
 out << (get_phi<uint64_t>(m) * g).sum() << '\n';
 return 0;
}
