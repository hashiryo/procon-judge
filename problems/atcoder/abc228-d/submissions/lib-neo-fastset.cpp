// NeoLibrary の FastSet (neo/base/ds/set/FastSet.hpp) に空いている位置を持ち、次の空きを next で引く (見つからなければ先頭から)。
// 入出力は NeoLibrary の Scanner と Printer。
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/set/FastSet.hpp"
int main() {
  Scanner in;
  Printer out;
  int Q;
  in >> Q;
  constexpr int N = 1 << 20;
  FastSet empty(N, [](int) { return true; });
  std::vector<long long> A(N, -1);
  while (Q--) {
    long long t, x;
    in >> t >> x;
    const int h = int(x % N);
    if (t == 2) out << A[h] << '\n';
    else {
      int p = empty.next(h);
      if (p < 0) p = empty.next(0);
      A[p] = x, empty.erase(p);
    }
  }
}
