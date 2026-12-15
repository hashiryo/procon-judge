#pragma once
// 期待出力を作る参照実装。ライブラリを使わず、操作の時間の分割統治 (CDQ) で解く。
// 辺ごとに、足した操作の次から消した操作までを生きている区間 [birth, death) とし、区間 [lo, hi) を
// 再帰で半分に分ける。ノードの区間をすっぽり覆う辺は、そこで偶奇つきの union-find に足す。覆わない辺は、
// 交わる子だけに配る。幅が 1 になったら、そこが問いなら答えを出す。戻るときに rollback で足した辺を
// 戻す。再帰の深さは log q。
// 二部かどうかは、奇閉路を作る辺が出たときにその端点を色 0 で目印の頂点につないで覚える。目印の頂点が
// 孤立していれば二部。目印も union-find の履歴に載るので、rollback だけで一緒に戻る。
#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  struct Edge {
    int u, v, birth, death;  // 生きている操作の区間 [birth, death)
  };
  struct Dsu {
    std::vector<int> p;   // p[x] < 0 なら根で、絶対値が大きさ。そうでなければ親
    std::vector<char> c;  // 親との色の差
    std::vector<std::pair<int, int>> hist;  // 合併した {子, 合併前の p[子]}
    int marker;
    explicit Dsu(int n) : p(std::size_t(n) + 1, -1), c(std::size_t(n) + 1, 0), marker(n) {}

    // 根と、根までの色の差を返す。
    int root(int x, int& col) const {
      col = 0;
      while (p[x] >= 0) col ^= c[x], x = p[x];
      return x;
    }
    int find(int x) const {
      while (p[x] >= 0) x = p[x];
      return x;
    }
    int time() const { return int(hist.size()); }
    void rollback(int t) {
      while (int(hist.size()) > t) {
        const auto [v, pv] = hist.back();
        hist.pop_back();
        p[p[v]] -= pv, p[v] = pv;
      }
    }
    // u と v の色の差が want (0: 同じ、1: 違う) になるように課す。
    // 0: 合併した、1: 前から成り立っていた、2: 矛盾した。
    int unite(int u, int v, int want) {
      int cu, cv;
      int a = root(u, cu), b = root(v, cv);
      const int diff = cu ^ cv;
      if (a == b) return diff == want ? 1 : 2;
      if (p[a] > p[b]) std::swap(a, b), std::swap(cu, cv);
      hist.push_back({b, p[b]});
      p[a] += p[b], p[b] = a;
      c[b] = char(want ^ diff);
      return 0;
    }
    void add(int u, int v) {
      if (unite(u, v, 1) == 2) unite(u, marker, 0);
    }
    bool bipartite() const { return -p[find(marker)] == 1; }
  };

  int n, k;
  std::vector<Edge> edges;
  std::vector<std::array<long long, 3>> ops;
  std::vector<char> ans;

  explicit Solver(int n_) : n(n_) {}

  void fill_answers(Dsu& dsu, int lo, int hi) {
    const bool b = dsu.bipartite();
    for (int i = lo; i < hi; ++i)
      if (ops[i][0] == 2) ans.push_back(b ? 1 : 0);
  }
  void solve(Dsu& dsu, int lo, int hi, const std::vector<int>& ids) {
    const int t = dsu.time();
    if (ids.empty()) {
      fill_answers(dsu, lo, hi);
      return;
    }
    if (hi - lo == 1) {
      for (const int id : ids) dsu.add(edges[id].u, edges[id].v);
      fill_answers(dsu, lo, hi);
      dsu.rollback(t);
      return;
    }
    const int mid = (lo + hi) / 2;
    std::vector<int> left, right;
    for (const int id : ids) {
      const Edge& e = edges[id];
      if (e.birth <= lo && hi <= e.death) {
        dsu.add(e.u, e.v);
        continue;
      }
      if (e.birth < mid && e.death > lo) left.push_back(id);
      if (e.birth < hi && e.death > mid) right.push_back(id);
    }
    solve(dsu, lo, mid, left);
    solve(dsu, mid, hi, right);
    dsu.rollback(t);
  }

  std::vector<char> run(const std::vector<std::array<long long, 3>>& raw) {
    ops = raw;
    k = int(ops.size());
    ans.clear();
    if (k == 0) return ans;
    edges.clear();
    std::vector<int> eu, ev, birth, death;
    std::map<std::pair<int, int>, std::vector<int>> stk;
    for (int i = 0; i < k; ++i) {
      const auto& e = ops[i];
      if (e[0] == 0) {
        const int id = int(eu.size());
        eu.push_back(int(e[1])), ev.push_back(int(e[2]));
        birth.push_back(i + 1), death.push_back(k);
        const int u = int(e[1]), v = int(e[2]);
        stk[{std::min(u, v), std::max(u, v)}].push_back(id);
      } else if (e[0] == 1) {
        const int u = int(e[1]), v = int(e[2]);
        auto it = stk.find({std::min(u, v), std::max(u, v)});
        death[it->second.back()] = i;
        it->second.pop_back();
        if (it->second.empty()) stk.erase(it);
      }
    }
    for (int id = 0; id < int(eu.size()); ++id)
      if (birth[id] < death[id]) edges.push_back({eu[id], ev[id], birth[id], death[id]});
    std::vector<int> ids(edges.size());
    for (int i = 0; i < int(ids.size()); ++i) ids[i] = i;
    Dsu dsu(n);
    solve(dsu, 0, k, ids);
    return ans;
  }
};
