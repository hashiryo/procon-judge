// NeoLibrary の RangeAddRangeGcd (neo/base/ds/range/RangeAddRangeGcd.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/RangeAddRangeGcd.hpp"
int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<std::int64_t> a(n);
  in >> a;
  RangeAddRangeGcd<std::int64_t> data(a);
  int m;
  in >> m;
  for (int i= 0; i < m; ++i) {
    std::int64_t t;
    int l, r;
    in >> t >> l >> r;
    if (t == 0) out << data.gcd(l - 1, r) << '\n';
    else data.add(l - 1, r, t);
  }
}
