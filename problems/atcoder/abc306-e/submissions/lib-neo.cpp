// NeoLibrary の PrioritySum (neo/base/ds/set/PrioritySum.hpp) を使う。数列は長さ N ではじめは全部 0 で、
// 更新のたびに古い値を消して新しい値を足し、上位 K 個の和を出す。入出力は NeoLibrary の Scanner と Printer。
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/set/PrioritySum.hpp"
int main() {
  Scanner in;
  Printer out;
  int n, k, q;
  in >> n >> k >> q;
  PrioritySum<long long> ps(k);
  std::vector<long long> a(n, 0);
  for (int i = 0; i < n; ++i) ps.insert(0);
  for (int i = 0; i < q; ++i) {
    int x;
    long long y;
    in >> x >> y;
    --x;
    ps.erase(a[x]);
    a[x] = y;
    ps.insert(y);
    out << ps.sum() << '\n';
  }
}
