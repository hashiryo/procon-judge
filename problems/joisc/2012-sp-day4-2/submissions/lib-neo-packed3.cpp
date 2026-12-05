// 融合永続, split, truncate
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木、D = 32) で書いたもの。
// コピー＆ペーストは S[0, c) + S[a, b) + S[c, |S|) を作ることなので、S を c で 2 つに割り (どちらも使う)、
// S[a, b) をその片方から取り出して間に挟む。split3 で 3 片を作って両端を捨てるより、節を組む回数が少ない。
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
    auto [p, q] = s.split(c);  // p = S[0, c)、q = S[c, |S|)。どちらも使う
    P y;                       // y = S[a, b)
    if (b <= c) {
      P w;
      tie(w, y) = p.split(a);  // w = S[0, a) は捨てる
      y.truncate(b - a);
    } else if (c <= a) {
      P w;
      tie(w, y) = q.split(a - c);  // w = S[c, a) は捨てる
      y.truncate(b - a);
    } else {  // a < c < b: S[a, b) = p[a, c) + q[0, b - c)
      P w;
      tie(w, y) = p.split(a);  // w = S[0, a) は捨てる
      P z = q;
      z.truncate(b - c);
      y = y + z;
    }
    s = p + y + q;
    s.truncate(M);
    if (P::pool_empty()) P::gc(s);
  }
  const auto ans = s.dump();
  cout << string(ans.begin(), ans.end()) << '\n';
  return 0;
}
