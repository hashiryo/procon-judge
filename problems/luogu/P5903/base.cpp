// https://www.luogu.com.cn/problem/P5903
//
// n 頂点の根付き木が親の列 f_1..f_n で与えられる (f_i = 0 なら i が根)。問いはプログラムの中で作る。
// seed s と xorshift の get が与えられ、i 番目の問いは
//   x_i = ((get(s) xor ans_{i-1}) mod n) + 1
//   k_i = ((get(s) xor ans_{i-1}) mod d_{x_i})   (d は根を 1 とする深さ、ans_0 = 0)
// で、答え ans_i は x_i の k_i 個上の祖先。xor_{i=1..q} (i * ans_i) を出力する。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<int>& par, int q, unsigned int s);  // par[v] は親 (根は -1)
//     unsigned long long run();                                      // 上の xor
//   };
// 構築子と run を合わせて測る。前処理の重さが形ごとに違うので、どちらも計測区間の中に置く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  unsigned int s;
  must_scan(scanf("%d %d %u", &n, &q, &s), 3);
  vector<int> par(n);
  for (int i = 0; i < n; ++i) {
    int f;
    must_scan(scanf("%d", &f), 1);
    par[i] = f - 1;
  }

  auto t0 = chrono::steady_clock::now();
  Solver sol(n, par, q, s);
  const unsigned long long ans = sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(vector<unsigned long long>{ans});
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
