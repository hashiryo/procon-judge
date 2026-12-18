// 凸多角形への O(log N) の問い合わせ (自作)。
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<array<i64, 2>> &ps);  // 反時計回りの狭義凸多角形。計測区間の中。
//     int where(i64 x, i64 y);                 // +1: 内, 0: 周上, -1: 外
//     i64 extreme(i64 dx, i64 dy);             // 頂点との内積の最大値
//     array<i64, 4> tangent(i64 x, i64 y);     // 外の点からの接点 2 つの座標を辞書順に
//   };
//
// 問い合わせは 3 種類で、行の先頭が 1、2、3 のどれか。1 は IN、ON、OUT、2 は内積の最大値、
// 3 は接点の座標 "x1 y1 x2 y2" を出す。頂点の並びの始まり (入力の何番目か) に依らない答えにするため、
// 接点の 2 点は x の小さい順 (同じなら y の小さい順) に出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<array<i64, 2>> ps(n);
  for (auto &p : ps) must_scan(scanf("%lld %lld", &p[0], &p[1]), 2);
  int q;
  must_scan(scanf("%d", &q), 1);
  vector<array<i64, 3>> qs(q);
  for (auto &e : qs) must_scan(scanf("%lld %lld %lld", &e[0], &e[1], &e[2]), 3);

  string out;
  out.reserve((size_t)q * 8);

  const auto t0 = chrono::steady_clock::now();
  Solver sol(ps);
  for (const auto &e : qs) {
    if (e[0] == 1) {
      const int s = sol.where(e[1], e[2]);
      out += s > 0 ? "IN\n" : s < 0 ? "OUT\n" : "ON\n";
    } else if (e[0] == 2) {
      out += to_string(sol.extreme(e[1], e[2]));
      out += '\n';
    } else {
      const auto r = sol.tangent(e[1], e[2]);
      out += to_string(r[0]), out += ' ', out += to_string(r[1]), out += ' ';
      out += to_string(r[2]), out += ' ', out += to_string(r[3]), out += '\n';
    }
  }
  const auto t1 = chrono::steady_clock::now();

  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
