#pragma once
// 比べる相手。NeoLibrary の 2027-01-02 までの StaticTopTree (_shared/old-neo/StaticTopTree.hpp に写し) を使う。
// 根を 0 に固定した point_set_tree_path_composite_sum_fixed_root を解く。
// 道のクラスタの要約は 4 つ組 (a, b, sp, sq)。上端の親から入る 1 次関数を (p, q) とすると、
// 下端の 1 次関数は (a p, b p + q)、クラスタの内側の和は p sp + q sq になる。頂点 v のクラスタは
// 親への辺 (b_e, c_e) を含み、a = b_e, b = c_e, sp = b_e A_v + c_e, sq = 1。軽い子の点クラスタは
// 和の係数 (sp, sq) だけを持ち、add_vertex が親への辺をかけて足す。根の親への辺は単位元 (1, 0) なので、
// 木全体の和は根のクラスタの sp。1 クエリ O(log N)。
#include <array>
#include <utility>
#include <vector>

#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/old-neo/StaticTopTree.hpp"

struct Solver {
  static constexpr u32 MOD = 998244353;
  using Z = ZMod<998244353>;

  struct Path {
    Z a, b, sp, sq;  // 下端の 1 次関数 (a p, b p + q)、内側の和 p sp + q sq
  };
  struct Point {
    Z sp, sq;  // 軽い子の部分木の和 p sp + q sq
  };

  struct FVertex {
    const Solver *s = nullptr;
    Path operator()(int v) const {
      const int e = s->par_edge[v];
      const Z b = e >= 0 ? Z(s->B[e]) : Z(1), c = e >= 0 ? Z(s->C[e]) : Z(0);
      return Path{b, c, b * Z(s->a[v]) + c, Z(1)};
    }
  };
  struct FAddVertex {
    const Solver *s = nullptr;
    Path operator()(const Point &p, int v) const {
      const int e = s->par_edge[v];
      const Z b = e >= 0 ? Z(s->B[e]) : Z(1), c = e >= 0 ? Z(s->C[e]) : Z(0);
      return Path{b, c, b * (p.sp + Z(s->a[v])) + c * (p.sq + Z(1)), p.sq + Z(1)};
    }
  };
  struct FCompress {
    Path operator()(const Path &up, const Path &down) const {
      return Path{up.a * down.a, up.a * down.b + up.b, up.sp + up.a * down.sp + up.b * down.sq, up.sq + down.sq};
    }
  };
  struct FRake {
    Point operator()(const Point &l, const Point &r) const { return Point{l.sp + r.sp, l.sq + r.sq}; }
  };
  struct FAddEdge {
    Point operator()(const Path &p, int) const { return Point{p.sp, p.sq}; }
  };
  using Stt = old_neo::StaticTopTree<Path, Point, FVertex, FCompress, FRake, FAddEdge, FAddVertex>;

  int n;
  std::vector<u32> a, B, C;
  const std::vector<std::array<u32, 4>> &qs;
  std::vector<int> par, par_edge, child_of_edge;
  Stt stt;
  std::vector<u32> ans;

  Solver(int n_, const std::vector<u32> &a_, const std::vector<std::array<int, 2>> &edges,
         const std::vector<u32> &b_, const std::vector<u32> &c_,
         const std::vector<std::array<u32, 4>> &queries)
      : n(n_), a(a_), B(b_), C(c_), qs(queries) {
    par.assign(n, -1), par_edge.assign(n, -1), child_of_edge.assign(n - 1, -1);
    std::vector<std::vector<std::pair<int, int>>> g(n);
    for (int i = 0; i + 1 < n; ++i) {
      g[edges[i][0]].push_back({edges[i][1], i});
      g[edges[i][1]].push_back({edges[i][0], i});
    }
    // 根 0 から辿って、親と親への辺を決める。
    std::vector<char> vis(n, 0);
    std::vector<int> st{0};
    vis[0] = 1;
    while (!st.empty()) {
      const int v = st.back();
      st.pop_back();
      for (const auto &[to, e] : g[v]) {
        if (vis[to]) continue;
        vis[to] = 1, par[to] = v, par_edge[to] = e, child_of_edge[e] = to, st.push_back(to);
      }
    }
    stt = Stt(n, edges, 0, FVertex{this}, FCompress{}, FRake{}, FAddEdge{}, FAddVertex{this}, Point{});
  }

  void run() {
    ans.assign(qs.size(), 0);
    for (std::size_t i = 0; i < qs.size(); ++i) {
      const std::array<u32, 4> &q = qs[i];
      if (q[0] == 0) {
        a[q[1]] = q[2];
        stt.update(int(q[1]));
      } else {
        const int e = int(q[1]);
        B[e] = q[2], C[e] = q[3];
        stt.update(child_of_edge[e]);
      }
      ans[i] = stt.root().sp.val();
    }
  }

  const std::vector<u32> &answers() const { return ans; }
};
