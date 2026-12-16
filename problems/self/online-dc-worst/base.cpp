// 強制オンラインの動的連結性の遅い形 (自作)。
//
// 提出は次を実装する。
//   string run(int n, const vector<array<int, 3>> &ops);
//
// ops は入力のままの (op, x, y)。復号は提出の中で行う。lastans を 0 から始め、u = x ^ lastans、
// v = y ^ lastans を実際の頂点番号 (1 始まり) とする。op が 0 なら辺 (u, v) を足し、1 なら辺 (u, v)
// を消す (どちらも存在が保証されている)。op が 2 なら u と v が連結かを "Y\n" か "N\n" で答え、
// 連結なら lastans を u に、そうでなければ v にする。
// グラフは単純 (自己ループと重複辺が無い)。先の操作は前の答えで復号するので、オンラインで処理することになる。
// n <= 32768、ops の長さ <= 100000。ケースは、段つきの実装 (OnlineDynamicConnectivity) が遅くなる
// 形 (代わりの辺が無い切り方、段の上げが要る切り方) と、速い型 (RandomizedOnlineDynamicConnectivity)
// が遅くなる形 (弦の多い側の遠い端に代わりの辺がある切り方) を集めてある。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32(), m = fs.next_i32();
  vector<array<int, 3>> ops(m);
  for (auto &e : ops) e[0] = fs.next_i32(), e[1] = fs.next_i32(), e[2] = fs.next_i32();

  auto t0 = chrono::steady_clock::now();
  const string ans = run(n, ops);
  auto t1 = chrono::steady_clock::now();

  fwrite(ans.data(), 1, ans.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
