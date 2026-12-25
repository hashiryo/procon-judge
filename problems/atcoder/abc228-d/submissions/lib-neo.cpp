// NeoLibrary の RangeSet (neo/base/ds/set/RangeSet.hpp) で、埋まった位置をつながった区間として持ち、次の空きを区間の右端から引く。
// 今の Library の lib.cpp を NeoLibrary に写した形。入出力は NeoLibrary の Scanner と Printer。
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/set/RangeSet.hpp"
int main() {
  Scanner in;
  Printer out;
  int Q;
  in >> Q;
  constexpr int M = (1 << 20) - 1;
  RangeSet<int> rs;
  std::vector<long long> A(M + 1, -1);
  while (Q--) {
    long long t, x;
    in >> t >> x;
    int h = x & M;
    auto cs = rs.covered_by(h);
    if (t == 2) out << (cs ? A[h] : -1) << '\n';
    else {
      if (cs) {
        h = (cs.r + 1) & M, cs = rs.covered_by(h);
        if (cs) h = (cs.r + 1) & M;
      }
      rs.insert(h), A[h] = x;
    }
  }
}
