// 融合永続, split, split3
// procon-judge の problems/_shared/seqbal/PackedSequenceWB.hpp (PackedSequence の釣り合いを重み平衡に替えたもの、D = 32) で書いた、永続の形。
// 置き場が伸びたら gc で今の列から届く節と葉だけを詰める。
#include <iostream>
#include <string>
#include <tuple>
#include "_shared/seqbal/PackedSequenceWB.hpp"
using namespace std;
signed main() {
  cin.tie(0);
  ios::sync_with_stdio(false);
  using P = PackedSequenceWB<char, true, 32>;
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
    if (s.size() > M) s = s.split(M).first;
    if (P::pool_empty()) P::gc(s);
  }
  const auto ans = s.dump();
  cout << string(ans.begin(), ans.end()) << '\n';
  return 0;
}
