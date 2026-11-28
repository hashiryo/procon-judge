// https://judge.yosupo.jp/problem/common_interval_decomposition_tree
//
// 提出は次を実装する。
//   struct Solver {
//     struct Node { int parent; int l; int r; bool linear; };  // 区間は半開 [l, r)
//     Solver(int n, const vector<int> &p);   // 順列を写すだけ (計測区間の外)
//     void run();                            // 木を求める。ここだけ測る
//     const vector<Node> &answer() const;    // 根は parent == -1
//   };
//
// 出力は問題文の形 (p_i r_i - 1 S_i) にハーネスが直す。頂点の番号は構築順で、
// 問題文の p_i < i は満たさない (判定サイトの checker は番号を問わない)。
//
// 入出力が重い問題なので、読むのは FastScanner、書くのは put_int で桁を直接置く。
// 8.5e5 頂点の出力で、to_string の連鎖の 1/3 ほどになる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-rmq.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  int n = in.next_i32();
  vector<int> p(n);
  for (auto &x : p) x = in.next_i32();

  Solver sol(n, p);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const vector<Solver::Node> &nodes = sol.answer();
  // 1 頂点あたり親・l・r (各 6 桁) と "linear\n" で最大 28 byte。余裕を見て 32 byte 取る。
  string out;
  out.resize(nodes.size() * 32 + 24);
  char *q = out.data();
  q = put_int(q, (long long)nodes.size());
  *q++ = '\n';
  for (const Solver::Node &v : nodes) {
    q = put_int(q, v.parent);
    *q++ = ' ';
    q = put_int(q, v.l);
    *q++ = ' ';
    q = put_int(q, v.r - 1);
    *q++ = ' ';
    if (v.linear) memcpy(q, "linear\n", 7), q += 7;
    else memcpy(q, "prime\n", 6), q += 6;
  }
  out.resize(q - out.data());
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
