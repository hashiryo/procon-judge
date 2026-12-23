#include "neo/algo/compute/nt/tetration.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

signed main() {
 Scanner in;
 Printer out;
 int T;
 in >> T;
 while(T--) {
  unsigned long long A, B, M;
  in >> A >> B >> M;
  out << mod_tetration(A, B, M) << '\n';
 }
}
