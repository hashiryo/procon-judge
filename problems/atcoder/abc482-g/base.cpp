// https://atcoder.jp/contests/abc482/tasks/abc482_g
//
// N 頂点 M 辺の単純無向グラフと、頂点ごとの上限 A_i が与えられる。辺を選んで、どの頂点 i の次数も A_i 以下にするとき、選べる辺の数の最大を求める (最大 b-マッチング)。テストケースは T 個。
//
// 提出は次を実装する。
//   struct Case {
//     int n;                       // 頂点の数
//     vector<int> a;               // a[i] = 頂点 i の上限 A_i (1 <= A_i <= n - 1)
//     vector<array<int, 2>> e;     // 辺 (0 <= u < v < n、重複なし)
//   };
//   struct Solver {
//     Solver(const vector<Case> &cases);  // 計測区間の外。
//     void run();                         // ここだけ測る。
//     const vector<int> &answer() const;  // 各テストケースの辺数の最大。
//   };
//
// 頂点 i に A_i 次元の区画を割り当て、辺 (u, v) の両端の要素を組にする。u の k 本目の辺の要素には、u の区画に座標 j の値 k^j を入れたベクトルを置く。どの A_u 本を選んでもヴァンデルモンドの行列式が 0 でないので、これは「頂点 i の要素は A_i 個まで」の分割マトロイドになる。よって答えは線形マトロイドのパリティの最大の組の数。
// テストデータは自作 (gen.py)。AtCoder はテストケースを公開していない。
#include "pj.hpp"
#include <algorithm>
#include <numeric>

struct Case {
  int n;
  vector<int> a;
  vector<array<int, 2>> e;
};

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<Case> cases(t);
  for (auto &c : cases) {
    int m;
    must_scan(scanf("%d %d", &c.n, &m), 2);
    c.a.resize(c.n);
    for (auto &x : c.a) must_scan(scanf("%d", &x), 1);
    c.e.resize(m);
    for (auto &e : c.e) {
      int u, v;
      must_scan(scanf("%d %d", &u, &v), 2);
      e = {u - 1, v - 1};
    }
  }

  Solver sol(cases);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const vector<int> &ans = sol.answer();
  string out;
  for (int i = 0; i < t; ++i) {
    const long long cap = accumulate(cases[i].a.begin(), cases[i].a.end(), 0LL) / 2;
    const int m = cases[i].e.size();
    // 選んだ辺の端点の次数の和は 2 |F| なので、答えは ΣA / 2 と辺の数を超えない。範囲外なら invalid と出す。
    if (ans[i] < 0 || ans[i] > min<long long>(m, cap)) out += "invalid: " + to_string(ans[i]) + '\n';
    else out += to_string(ans[i]) + '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
