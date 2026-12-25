// NeoLibrary の IntervalMap (neo/base/ds/range/IntervalMap.hpp、sirkit の写し) で、区間の代入と 1 点の取得をする。入出力は
// NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <limits>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/IntervalMap.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t n, q;
  in >> n >> q;
  IntervalMap<int> m(n, std::numeric_limits<int>::max());
  for (std::size_t i = 0; i < q; ++i) {
    int type;
    std::size_t l;
    in >> type >> l;
    if (type == 0) {
      std::size_t r;
      int x;
      in >> r >> x;
      m.assign(l, r + 1, x);
    } else out << m.get(l) << '\n';
  }
}
