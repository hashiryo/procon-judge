// 比べる相手。NeoLibrary の 2026-12-30 までの RangeAddRangeGcd (_shared/old-neo/RangeAddRangeGcd.hpp に写し) を使う。
// 入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の lib-neo.cpp と同じ。
#include <cstdint>
#include <vector>
#include "_shared/old-neo/RangeAddRangeGcd.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<std::int64_t> a(n);
  in >> a;
  old_neo::RangeAddRangeGcd<std::int64_t> data(a);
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
