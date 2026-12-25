// 融合永続, split, split3
// NeoLibrary の neo/base/ds/seq/WeightBalancedTree.hpp (永続の形) で書いたもの。置き場が伸びたら gc で今の列から届く節だけを詰める。
#include <iostream>
#include <string>
#include <tuple>
#include "neo/base/ds/seq/WeightBalancedTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
  using P = WeightBalancedTree<char, false, true>;
  int M;
  in >> M;
  string str;
  in >> str;
  P s(str.begin(), str.end());
  int N;
  in >> N;
  while (N--) {
    int a, b, c;
    in >> a >> b >> c;
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    if (s.size() > M) s = s.split(M).first;
    if (P::pool_empty()) P::gc(s);
  }
  const auto ans = s.dump();
  out << string(ans.begin(), ans.end()) << '\n';
  return 0;
}
