// 比べる相手。NeoLibrary の 2027-01-02 までの StaticTopTreeReroot (_shared/old-neo/StaticTopTree.hpp に写し) を使う。
// Library Checker の tree/point_set_tree_path_composite_sum を解く。
// 各頂点のクラスタは親への辺 (b_e, c_e) を含み、道のクラスタは上から順の合成 (au, bu) と下から順の合成
// (ad, bd)、上から入る分の和 (spu, squ)、下から入る分の和 (spd, sqd) を持つ。根 r を問いごとに変えるのは、
// root_at(r) で r の頂点クラスタから根まで上がり、兄弟の要約 (上から入るか下から入るか) を足して
// 木全体の和を作る。1 問 O(log N)。
#include "pj.hpp"

#include <array>
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/old-neo/StaticTopTree.hpp"

using Z = ZMod<998244353>;

struct Path {
  Z au, bu, ad, bd;  // 上から順 / 下から順の 1 次関数の合成
  Z spu, squ;        // 上から入る 1 次関数 (p, q) に対する和 p spu + q squ
  Z spd, sqd;        // 下から入る 1 次関数 (p, q) に対する和 p spd + q sqd
};
struct Point {
  Z sp, sq;  // 軽い子の部分木の和 p sp + q sq
};
struct RootedPath {
  Z at, bt;  // 上端の親の位置の 1 次関数
  Z ab, bb;  // 下端の位置の 1 次関数
  Z sum;     // 内側の和
};
struct RootedPoint {
  Z a, b;  // 境界の頂点の位置の 1 次関数
  Z sum;
};

int main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  std::vector<Z> a(n);
  for (auto &x : a) {
    u32 t;
    must_scan(scanf("%u", &t), 1);
    x = Z(t);
  }
  std::vector<std::array<int, 2>> edges(n - 1);
  std::vector<u32> eb(n - 1), ec(n - 1);
  for (int i = 0; i + 1 < n; ++i) {
    must_scan(scanf("%d %d", &edges[i][0], &edges[i][1]), 2);
    must_scan(scanf("%u %u", &eb[i], &ec[i]), 2);
  }
  // 根 0 で親と親への辺を決める (エンジンの構築の根と同じ)。
  std::vector<int> par(n, -1), pe(n, -1), child_of_edge(n - 1, -1);
  {
    std::vector<std::vector<std::pair<int, int>>> g(n);
    for (int i = 0; i + 1 < n; ++i) {
      g[edges[i][0]].push_back({edges[i][1], i});
      g[edges[i][1]].push_back({edges[i][0], i});
    }
    std::vector<char> vis(n, 0);
    std::vector<int> st{0};
    vis[0] = 1;
    while (!st.empty()) {
      const int v = st.back();
      st.pop_back();
      for (const auto &[to, e] : g[v]) {
        if (vis[to]) continue;
        vis[to] = 1, par[to] = v, pe[to] = e, child_of_edge[e] = to, st.push_back(to);
      }
    }
  }
  // 頂点 v の親への辺。根は単位元 (1, 0)。
  auto edge_bc = [&](int v) {
    return pe[v] < 0 ? std::array<Z, 2>{Z(1), Z(0)} : std::array<Z, 2>{Z(eb[pe[v]]), Z(ec[pe[v]])};
  };
  auto vertex = [&](int v) {
    const auto [b, c] = edge_bc(v);
    return Path{b, c, b, c, b * a[v] + c, Z(1), a[v], Z(1)};
  };
  auto add_vertex = [&](const Point &p, int v) {
    const auto [b, c] = edge_bc(v);
    return Path{b, c, b, c, b * (p.sp + a[v]) + c * (p.sq + Z(1)), p.sq + Z(1), p.sp + a[v], p.sq + Z(1)};
  };
  auto compress = [](const Path &u, const Path &d) {
    return Path{u.au * d.au,
                u.au * d.bu + u.bu,
                d.ad * u.ad,
                d.ad * u.bd + d.bd,
                u.spu + u.au * d.spu + u.bu * d.squ,
                u.squ + d.squ,
                d.spd + d.ad * u.spd + d.bd * u.sqd,
                d.sqd + u.sqd};
  };
  auto rake = [](const Point &l, const Point &r) { return Point{l.sp + r.sp, l.sq + r.sq}; };
  auto add_edge = [](const Path &p, int) { return Point{p.spu, p.squ}; };
  auto rooted_vertex = [&](const Point &light, int v) {
    const auto [b, c] = edge_bc(v);
    return RootedPath{b, c, Z(1), Z(0), light.sp + a[v]};
  };
  auto add_vertex_rooted = [&](const RootedPoint &rp, int v) {
    const auto [b, c] = edge_bc(v);
    return RootedPath{rp.a * b, rp.a * c + rp.b, rp.a, rp.b, rp.sum + rp.a * a[v] + rp.b};
  };
  auto compress_rooted = [](const RootedPath &acc, const Path &s, bool acc_is_up) {
    if (acc_is_up)
      return RootedPath{acc.at, acc.bt, acc.ab * s.au, acc.ab * s.bu + acc.bb,
                        acc.sum + acc.ab * s.spu + acc.bb * s.squ};
    return RootedPath{acc.at * s.ad, acc.at * s.bd + acc.bt, acc.ab, acc.bb, acc.sum + acc.at * s.spd + acc.bt * s.sqd};
  };
  auto rake_rooted = [](const RootedPoint &acc, const Point &s) {
    return RootedPoint{acc.a, acc.b, acc.sum + acc.a * s.sp + acc.b * s.sq};
  };
  auto add_edge_rooted = [](const RootedPath &acc, int) { return RootedPoint{acc.at, acc.bt, acc.sum}; };

  auto stt = old_neo::make_static_top_tree_reroot<Path, Point, RootedPath, RootedPoint>(
      n, edges, 0, vertex, compress, rake, add_edge, add_vertex, rooted_vertex, add_vertex_rooted, compress_rooted,
      rake_rooted, add_edge_rooted, Point{Z(0), Z(0)});

  std::vector<u32> ans(q);
  for (int i = 0; i < q; ++i) {
    int t, idx;
    u32 x, y = 0, r;
    must_scan(scanf("%d %d %u", &t, &idx, &x), 3);
    if (t == 1) must_scan(scanf("%u", &y), 1);
    must_scan(scanf("%u", &r), 1);
    if (t == 0) {
      a[idx] = Z(x);
      stt.update(idx);
    } else {
      eb[idx] = x, ec[idx] = y;
      stt.update(child_of_edge[idx]);
    }
    ans[i] = stt.root_at(int(r)).sum.val();
  }
  print_all(ans);
  return 0;
}
