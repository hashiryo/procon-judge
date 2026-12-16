#pragma once
// 期待出力を作る参照実装。ライブラリを使わず、連結成分のラベルを張り替える形で解く。
// 辺を消したときは u の側を幅優先でたどり、v に届かなければ切れた側に新しいラベルを振る。
// 辺を足したときは小さい側をたどって、大きい側のラベルに付け替える。問いはラベルの比較で答える。
// 木も Link-Cut Tree も使わないので、OnlineDynamicConnectivity を直しても期待出力は変わらない。
// 1 回の操作は、切った所の側の頂点と辺の数に比例する。
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>
#include "pj.hpp"

namespace online_dc_worst_reference {
class Solver {
 public:
  explicit Solver(int n)
      : n_(n), adj_(std::size_t(n)), eu_(), ev_(), alive_(), comp_(std::size_t(n)), sz_(std::size_t(n), 1),
        mark_(std::size_t(n), 0), stamp_(0), vis_() {
    for (int i = 0; i < n; ++i) comp_[std::size_t(i)] = i;
  }

  void link(int u, int v) {
    const int cu = comp_[std::size_t(u)], cv = comp_[std::size_t(v)];
    if (cu != cv) {
      int a = u, b = v, ca = cu, cb = cv;
      if (sz_[std::size_t(ca)] > sz_[std::size_t(cb)]) std::swap(a, b), std::swap(ca, cb);
      bfs(a);
      for (const int x : vis_) comp_[std::size_t(x)] = cb;
      sz_[std::size_t(cb)] += sz_[std::size_t(ca)], sz_[std::size_t(ca)] = 0;
    }
    const int id = int(eu_.size());
    eu_.push_back(u), ev_.push_back(v), alive_.push_back(1);
    adj_[std::size_t(u)].push_back(id), adj_[std::size_t(v)].push_back(id);
  }

  void cut(int u, int v) {
    // グラフは単純なので、生きている辺 (u, v) は 1 本だけ。
    int id = -1;
    for (const int i : adj_[std::size_t(u)])
      if (alive_[std::size_t(i)] && (eu_[std::size_t(i)] ^ ev_[std::size_t(i)] ^ u) == v) {
        id = i;
        break;
      }
    alive_[std::size_t(id)] = 0;
    bfs(u);
    if (mark_[std::size_t(v)] == stamp_) return;  // 代わりの辺がある
    const int label = int(sz_.size()), side = int(vis_.size());
    sz_.push_back(side);
    sz_[std::size_t(comp_[std::size_t(u)])] -= side;
    for (const int x : vis_) comp_[std::size_t(x)] = label;
  }

  bool connected(int u, int v) const { return comp_[std::size_t(u)] == comp_[std::size_t(v)]; }

 private:
  void bfs(int s) {
    vis_.clear();
    ++stamp_;
    mark_[std::size_t(s)] = stamp_;
    vis_.push_back(s);
    for (std::size_t h = 0; h < vis_.size(); ++h) {
      const int x = vis_[h];
      for (const int id : adj_[std::size_t(x)]) {
        if (!alive_[std::size_t(id)]) continue;
        const int y = eu_[std::size_t(id)] ^ ev_[std::size_t(id)] ^ x;
        if (mark_[std::size_t(y)] != stamp_) mark_[std::size_t(y)] = stamp_, vis_.push_back(y);
      }
    }
  }

  int n_;
  std::vector<std::vector<int>> adj_;
  std::vector<int> eu_, ev_;
  std::vector<char> alive_;
  std::vector<int> comp_, sz_;
  std::vector<int> mark_;
  int stamp_;
  std::vector<int> vis_;
};
}  // namespace online_dc_worst_reference

inline std::string run(int n, const std::vector<std::array<int, 3>> &ops) {
  online_dc_worst_reference::Solver dc(n);
  int last = 0;
  std::string out;
  out.reserve(ops.size() * 2);
  for (const auto &e : ops) {
    const int u = e[1] ^ last, v = e[2] ^ last;
    if (e[0] == 0) dc.link(u - 1, v - 1);
    else if (e[0] == 1) dc.cut(u - 1, v - 1);
    else {
      const bool connected = dc.connected(u - 1, v - 1);
      out += connected ? "Y\n" : "N\n";
      last = connected ? u : v;
    }
  }
  return out;
}
