// 融合永続, split, split3, truncate
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木、D = 32) で書いたもの。
// 切り捨てに split(M).first ではなく truncate(M) を使う (切って捨てる側を組まない)。
// 置き場が伸びたら gc で今の列から届く節と葉だけを詰める。
#include <iostream>
#include <string>
#include <tuple>
#include "neo/base/ds/seq/PackedSequence.hpp"
using namespace std;
signed main() {
  cin.tie(0);
  ios::sync_with_stdio(false);
  using P = PackedSequence<char, true, 32>;
  int M;
  cin >> M;
  string str;
  cin >> str;
  P s(str.begin(), str.end());
  int N;
  cin >> N;
  while (N--) {
    int a, b, c;
    cin >> a >> b >> c;
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    s.truncate(M);
    if (P::pool_empty()) P::gc(s);
  }
  const auto ans = s.dump();
  cout << string(ans.begin(), ans.end()) << '\n';
  return 0;
}
