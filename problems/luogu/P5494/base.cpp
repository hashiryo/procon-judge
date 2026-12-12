// 【模板】线段树分裂 (洛谷 P5494)
//
// 値が 1 から n までの多重集合が 1 つあり、次の 5 種類の操作を m 回する。
//   0 p x y: 多重集合 p の値 x 以上 y 以下を、新しい多重集合へ移す (新しい番号は 2 から順に振る)
//   1 p t  : 多重集合 t を p に併合する (t は以後の操作に出てこない)
//   2 p x q: p に値 q を x 個足す
//   3 p x y: p の値 x 以上 y 以下の個数を答える
//   4 p k  : p で k 番目に小さい値を答える。その要素が無ければ -1
// 1 <= n, m <= 2e5。問題文は Hydro の写しで読んだ (洛谷のページは開けない)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<long long> &a);                    // a[i] は値 i (0 始まり) の個数。構築はしない。
//     vector<long long> run(const vector<array<long long, 4>> &ops);  // ここだけ測る。
//   };
//   ops の (種類, p, x, y) は、多重集合を 0 始まり (最初の集合が 0) にしたもの。
//     0 p x y: 値 x 以上 y 以下を新しい集合へ移す (x, y は 0 始まりで y は含む)
//     1 p t  : t を p に併合する
//     2 p x q: 値 q を x 個足す (q は 0 始まり)
//     3 p x y: 値 x 以上 y 以下の個数
//     4 p k  : k 番目 (1 始まり) に小さい値 (0 始まり)。無ければ -1
//   run は 3 と 4 の答えを、操作の順に返す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32(), m = in.next_i32();
  vector<long long> a(n);
  for (auto &x : a) x = in.next_int();
  vector<array<long long, 4>> ops(m);
  for (auto &e : ops) {
    e[0] = in.next_int(), e[1] = in.next_int() - 1;
    if (e[0] == 1) {
      e[2] = in.next_int() - 1, e[3] = 0;
    } else if (e[0] == 2) {
      e[2] = in.next_int(), e[3] = in.next_int() - 1;
    } else if (e[0] == 4) {
      e[2] = in.next_int(), e[3] = 0;
    } else {
      e[2] = in.next_int() - 1, e[3] = in.next_int() - 1;
    }
  }

  Solver sol(n, a);
  auto t0 = chrono::steady_clock::now();
  vector<long long> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
