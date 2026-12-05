// 自作の問題。木の Prüfer 列 (符号化) と、Prüfer 列から木への復号を、木の形と大きさを変えて測る。
// 部品は NeoLibrary の neo/base/ds/tree/prufer_code.hpp。
//
// 提出は次を実装する。
//   struct Solver {
//     vector<int> encode(int n, const vector<pair<int, int>>& edges);  // 木の Prüfer 列。長さ max(n - 2, 0)
//     vector<pair<int, int>> decode(const vector<int>& code);          // 列の表す木の辺。長さ code.size() + 1
//   };
//
// 入力の 1 行目はブロックの数 T。ブロックは次のどちらか。
//   e n u1 v1 ... u_{n-1} v_{n-1}   木の辺の列 (頂点は 0 以上 n 未満、順序は任意)
//   d n c1 ... c_{n-2}              Prüfer 列
// 計測はブロックごとに encode か decode の 1 回で、その和を出す。decode の出力は、各辺を (小さい方, 大きい方) に
// 直して並べ替えた辺の列 (2 個ずつ) にする。並べ替えは計測の外でやる。空の答えは "-" にする。
#include <algorithm>
#include <string>
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  struct Block {
    bool encode;
    int n;
    vector<pair<int, int>> edges;
    vector<int> code;
  };
  vector<Block> bs(t);
  for (auto &b : bs) {
    char kind[8];
    must_scan(scanf("%7s %d", kind, &b.n), 2);
    b.encode = kind[0] == 'e';
    if (b.encode) {
      b.edges.resize(b.n >= 2 ? b.n - 1 : 0);
      for (auto &e : b.edges) must_scan(scanf("%d %d", &e.first, &e.second), 2);
    } else {
      b.code.resize(b.n >= 2 ? b.n - 2 : 0);
      for (auto &c : b.code) must_scan(scanf("%d", &c), 1);
    }
  }

  vector<vector<int>> ans(t);
  long long ns = 0;
  Solver sol;
  for (int i = 0; i < t; ++i) {
    if (bs[i].encode) {
      auto t0 = chrono::steady_clock::now();
      ans[i] = sol.encode(bs[i].n, bs[i].edges);
      auto t1 = chrono::steady_clock::now();
      ns += chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
    } else {
      auto t0 = chrono::steady_clock::now();
      auto es = sol.decode(bs[i].code);
      auto t1 = chrono::steady_clock::now();
      ns += chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
      for (auto &e : es)
        if (e.first > e.second) std::swap(e.first, e.second);
      std::sort(es.begin(), es.end());
      ans[i].reserve(es.size() * 2);
      for (auto &e : es) ans[i].push_back(e.first), ans[i].push_back(e.second);
    }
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
