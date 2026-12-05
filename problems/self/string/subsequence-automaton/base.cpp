// 自作の問題。部分列オートマトン (列 s の各位置から、次に文字 c が出る位置を引く表) の構築と問いを測る。
// 部品は NeoLibrary の neo/base/ds/string/SubsequenceAutomaton.hpp。
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const string& s);  // s の文字は 'a' から 'z'
//     int next(int i, int c) const;      // s[i..] で最初に文字 'a'+c が出る位置。無ければ s.size()
//   };
//
// 1 行目はブロックの数 T。ブロックは次の形。
//   n q
//   s           長さ n の文字列 (英小文字)
//   i1 c1 ... iq cq
// i は 0 以上 n 以下、c は 0 以上 26 未満で、c の文字が s に出ないこともある。ブロックごとに構築と q 個の
// 問いを測って足す。答えはブロックごとに 32 個ずつ 1 行に並べる。
#include <string>
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<string> ss(t);
  vector<vector<pair<int, int>>> qss(t);
  for (int i = 0; i < t; ++i) {
    int n, q;
    must_scan(scanf("%d %d", &n, &q), 2);
    ss[i] = read_token();
    if ((int)ss[i].size() != n) {
      fprintf(stderr, "bad string length %d (%d)\n", (int)ss[i].size(), n);
      return 1;
    }
    qss[i].resize(q);
    for (auto &e : qss[i]) must_scan(scanf("%d %d", &e.first, &e.second), 2);
  }

  vector<vector<int>> ans(t);
  long long ns = 0;
  for (int i = 0; i < t; ++i) {
    ans[i].assign(qss[i].size(), 0);
    auto t0 = chrono::steady_clock::now();
    {
      Solver sol(ss[i]);
      int *out = ans[i].data();
      for (size_t k = 0; k < qss[i].size(); ++k) out[k] = sol.next(qss[i][k].first, qss[i][k].second);
    }
    auto t1 = chrono::steady_clock::now();
    ns += chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
  }

  string out;
  for (int i = 0; i < t; ++i) {
    const auto &v = ans[i];
    for (size_t k = 0; k < v.size(); ++k) {
      out += to_string(v[k]);
      if (k % 32 == 31 || k + 1 == v.size()) out += '\n';
      else out += ' ';
    }
    if (v.empty()) out += "-\n";
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics(ns);
}
