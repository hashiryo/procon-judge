#pragma once
// 試作 (yosupo-point-set-tree-path-composite-sum-fixed-root) の汎用の二分木 (_shared/segheavy/_generic_jump.hpp) を使う。木の形以外は元の提出と同じ。
// 根を 0 に固定した木。頂点 v から根へ向かう辺の合成を (P_v, Q_v) と書くと P(v) = P_v a_v + Q_v。
// 辺 e (親 p、子 c) の関数を (b, c) から (b', c') に変えると、部分木 c の (P_v, Q_v) は一斉に
//   (P_v, Q_v) <- (m P_v, m Q_v + d),  m = b' / b,  d = P_p (c' - m c) + (1 - m) Q_p
// へ変わる (P_p, Q_p は親 p のいまの値)。部分木は Euler tour 上で連続な区間なので、
// 区間への 1 次変換と区間和を持つ遅延セグメント木に載せる。葉は (P_v, Q_v) も覚え、
// a_w の変更は V_w = P_w x + Q_w への 1 点更新にする。1 クエリ O(log N)。
#include <array>
#include <utility>
#include <vector>

#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/segheavy/_generic_jump.hpp"

struct Solver {
  static constexpr u32 MOD = 998244353;
  using Z = ZMod<998244353>;

  // 葉は (和, P_v, Q_v) を持つ。和は区間の V の総和で、P_v と Q_v は意味を持つのは葉だけ
  // (節では op が 0 を返す)。作用 {m, d} は x -> m x + d。
  struct Mono {
    struct T {
      Z sum, p, q;
    };
    using E = std::array<Z, 2>;
    static T ti() { return {Z(), Z(), Z()}; }
    static T op(const T &l, const T &r) { return {l.sum + r.sum, Z(), Z()}; }
    static void mp(T &v, const E &f, int len) {
      v.sum = f[0] * v.sum + f[1] * Z(len);
      v.p = f[0] * v.p;
      v.q = f[0] * v.q + f[1];
    }
    static void cp(E &pre, const E &suf) { pre = {suf[0] * pre[0], suf[0] * pre[1] + suf[1]}; }
  };

  struct Init {
    std::vector<int> par, par_edge, tin, sub, child_of_edge, vert;
    std::vector<Z> Pv, Qv;  // 頂点の番号順の根からの合成
    std::vector<Z> V0;      // Euler tour の位置 i の V
  };

  static Init make_init(int n, const std::vector<std::array<int, 2>> &edges,
                        const std::vector<u32> &a, const std::vector<u32> &b,
                        const std::vector<u32> &c) {
    Init in;
    in.par.assign(n, -1);
    in.par_edge.assign(n, -1);
    in.tin.assign(n, 0);
    in.sub.assign(n, 1);
    in.child_of_edge.assign(n - 1, -1);

    std::vector<std::vector<std::pair<int, int>>> g(n);
    for (int i = 0; i + 1 < n; ++i) {
      g[edges[i][0]].push_back({edges[i][1], i});
      g[edges[i][1]].push_back({edges[i][0], i});
    }

    // 根 0 から preorder で巡る。部分木はこの並びで連続になる。
    in.vert.reserve(n);
    std::vector<char> vis(n, 0);
    std::vector<int> st;
    st.push_back(0);
    vis[0] = 1;
    while (!st.empty()) {
      const int v = st.back();
      st.pop_back();
      in.vert.push_back(v);
      for (const auto &e : g[v]) {
        if (vis[e.first]) continue;
        vis[e.first] = 1;
        in.par[e.first] = v;
        in.par_edge[e.first] = e.second;
        in.child_of_edge[e.second] = e.first;
        st.push_back(e.first);
      }
    }

    // 部分木の大きさ (preorder の後ろから親へ足す)。
    for (int i = n - 1; i >= 1; --i) in.sub[in.par[in.vert[i]]] += in.sub[in.vert[i]];
    for (int i = 0; i < n; ++i) in.tin[in.vert[i]] = i;

    // 根から頂点への合成。R_v = R_par * M_e。
    in.Pv.assign(n, Z());
    in.Qv.assign(n, Z());
    in.Pv[0] = 1;
    for (int i = 1; i < n; ++i) {
      const int v = in.vert[i], p = in.par[v], e = in.par_edge[v];
      in.Pv[v] = in.Pv[p] * Z(b[e]);
      in.Qv[v] = in.Pv[p] * Z(c[e]) + in.Qv[p];
    }

    in.V0.assign(n, Z());
    for (int i = 0; i < n; ++i) {
      const int v = in.vert[i];
      in.V0[i] = in.Pv[v] * Z(a[v]) + in.Qv[v];
    }
    return in;
  }

  int n;
  std::vector<u32> a, B, C;
  const std::vector<std::array<u32, 4>> &qs;
  Init in;
  SegmentTree<Mono> seg;
  std::vector<u32> ans;

  Solver(int n_, const std::vector<u32> &a_,
         const std::vector<std::array<int, 2>> &edges,
         const std::vector<u32> &b_, const std::vector<u32> &c_,
         const std::vector<std::array<u32, 4>> &queries)
      : n(n_), a(a_), B(b_), C(c_), qs(queries),
        in(make_init(n_, edges, a_, b_, c_)),
        seg(n_, [&](int i) {
          const int v = in.vert[i];
          return Mono::T{in.V0[i], in.Pv[v], in.Qv[v]};
        }) {}

  void run() {
    ans.assign(qs.size(), 0);
    for (std::size_t i = 0; i < qs.size(); ++i) {
      const std::array<u32, 4> &qq = qs[i];
      if (qq[0] == 0) {
        const int w = (int)qq[1];
        const Mono::T t = seg.get(in.tin[w]);
        seg.set(in.tin[w], {t.p * Z(qq[2]) + t.q, t.p, t.q});
      } else {
        const int e = (int)qq[1];
        const Z y = Z(qq[2]), z = Z(qq[3]);
        const int c = in.child_of_edge[e];
        const Mono::T t = seg.get(in.tin[in.par[c]]);
        const Z m = y * Z(B[e]).pow(MOD - 2);
        const Z d = t.p * (z - m * Z(C[e])) + (Z(1) - m) * t.q;
        const int l = in.tin[c], r = l + in.sub[c];
        seg.apply(l, r, {m, d});
        B[e] = qq[2];
        C[e] = qq[3];
      }
      ans[i] = seg.all_prod().sum.val();
    }
  }

  const std::vector<u32> &answers() const { return ans; }
};
