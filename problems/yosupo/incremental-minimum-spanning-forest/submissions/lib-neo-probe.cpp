#include "pj.hpp"
// Library Checker の graph/incremental_minimum_spanning_forest を、NeoLibrary の LinkCutTree の写しで解く。
// lib-neo.cpp と同じ (森の頂点と生きた辺をノードにして道の最大で差し替える) で、重い所だけ直した版。
//   - 節の値を (重み << 20 | 節の番号 + 1) の u64 1 語にする。節が 48 byte から 32 byte になり、
//     頂点の値 0 はどの辺よりも小さい。重みは 10^9 まで、節の番号は 2n までなので詰められる。
//   - 辺の節は n + m 個ではなく 2n-1 個で回す。外した辺の節をそのまま新しい辺に使い回す
//     (そのとき、節 -> いま持っている辺の番号を別の配列で持つ)。
//   - 連結性は UnionFind で見る。LCT の access を 1 辺あたり 2 回減らす。
//   - 成分を結ぶ辺は、空いている辺の節を s の子にしてから t の木を吊るす。新しい節の evert は
//     空回りするので、access は t の側の 1 回で済む。
//   - 連結したあとは MSF の最大の重みが増えない。n 回に 1 回出し直し、それ以上の辺は
//     木に触らずに捨てる (LinkCutTree の外でできる、読み取りだけの probe の代わり)。
#include "_shared/lct/lct_probe.hpp"

namespace {

// 道の積は詰めた 1 語の最大。頂点の 0 はどの辺よりも小さい。
struct MaxPack {
  using T = unsigned long long;
  using commute = void;
  static T ti() { return 0; }
  static T op(T a, T b) { return a > b ? a : b; }
};

// 連結性だけを見る UnionFind (経路の圧縮と、小さいほうを吊るす併合)。
struct UnionFind {
  std::vector<int> par;
  int groups;
  explicit UnionFind(int n): par(n, -1), groups(n) {}
  int find(int x) {
    int r = x;
    while (par[r] >= 0) r = par[r];
    while (x != r) {
      const int p = par[x];
      par[x] = r, x = p;
    }
    return r;
  }
  bool same(int a, int b) { return find(a) == find(b); }
  void unite(int a, int b) {
    a = find(a), b = find(b);
    if (a == b) return;
    if (par[a] > par[b]) std::swap(a, b);
    par[a] += par[b], par[b] = a;
    --groups;
  }
};

constexpr unsigned long long id_mask = (1ull << 20) - 1;

}  // namespace

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  LinkCutTree<MaxPack> lct(2 * n - 1);  // 0..n-1 が頂点、n..2n-2 が辺の節
  for (int v = 0; v < n; ++v) lct.init_value(v, 0);
  UnionFind uf(n);
  vector<int> eu(m), ev(m), ans(m), node_edge(2 * n - 1, -1);
  int merges = 0;               // 生きた辺の節の数 (n + merges まで使う)
  unsigned long long live_max = 0, w;
  int refresh = 0;
  for (int i = 0; i < m; ++i) {
    int s, t;
    must_scan(scanf("%d %d %llu", &s, &t, &w), 3);
    eu[i] = s, ev[i] = t;
    if (s == t) {  // 自己ループは必ず捨てる
      ans[i] = i;
      continue;
    }
    if (uf.groups == 1) {
      if (!refresh) {  // いまの MSF の最大の重みを出し直す
        live_max = 0, refresh = n;
        for (int j = 0; j < merges; ++j) {
          const unsigned long long key = lct.value(n + j) >> 20;
          if (live_max < key) live_max = key;
        }
      }
      --refresh;
      if (w >= live_max) {
        ans[i] = i;
        continue;
      }
    }
    if (!uf.same(s, t)) {  // 別の成分: 空いている節を挟んで結ぶ
      uf.unite(s, t);
      const int p = n + merges++;
      lct.init_value(p, (w << 20) | (p + 1));
      node_edge[p] = i;
      lct.link(p, s);  // 新しい節の evert は空回りする
      lct.link(t, p);  // ここだけ access が要る
      ans[i] = -1;
      continue;
    }
    const unsigned long long mx = lct.prod(s, t);  // 道のいちばん重い辺
    if (mx > (w << 20)) {                          // 重い辺と差し替える
      const int p = int(mx & id_mask) - 1, e = node_edge[p];
      lct.cut(eu[e], p), lct.cut(ev[e], p);
      lct.init_value(p, (w << 20) | (p + 1));
      node_edge[p] = i;
      lct.link(p, s), lct.link(t, p);
      ans[i] = e;
    } else {  // 新しい辺のほうが重いので捨てる
      ans[i] = i;
    }
  }
  print_all(ans, ' ');
}
