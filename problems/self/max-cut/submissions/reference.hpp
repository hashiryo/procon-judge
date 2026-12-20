#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な分枝限定。
// 頂点を 0 から n - 1 の固定の順で 1 つずつ割り当て、側 0 と側 1 の両方に置く枝に分かれる。最初の頂点は対称性から側 0 に固定する。
// 上界は、割り当てた頂点の間のカット cur、未割り当ての頂点ごとの「割り当てた側への辺で得られる最大 max(cnt0, cnt1)」の和 S、
// 未割り当てどうしの辺の数 EU の cur + S + EU と、n 頂点のグラフのカットは floor(n^2 / 4) 本以下であることの小さいほう。
// 下界は、固定の種の乱数で作った割り当てから 1 頂点反転の局所探索で求める。
// 隣接は隣接リストで持ち、還元や三角形による上界の強化、連結成分の分割はしない。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <vector>

namespace max_cut_reference {
using u64 = unsigned long long;
struct Rng {
  u64 x;
  explicit Rng(u64 seed) : x(seed) {}
  u64 next() {
    u64 z = (x += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
  }
};
int local_search(int n, const std::vector<std::vector<int>> &nbr) {
  const int kRestarts = 8, kPerturb = 8;
  Rng rng(0x243f6a8885a308d3ull);
  std::vector<char> side(n);
  int best = 0;
  for (int it = 0; it < kRestarts; ++it) {
    for (int i = 0; i < n; ++i) side[i] = char(rng.next() & 1);
    int cut = 0;
    for (int u = 0; u < n; ++u)
      if (side[u])
        for (int v : nbr[u])
          if (!side[v]) ++cut;
    auto optimize = [&]() {
      bool improved = true;
      while (improved) {
        improved = false;
        for (int v = 0; v < n; ++v) {
          int same = 0, diff = 0;
          for (int u : nbr[v]) (side[u] == side[v] ? same : diff)++;
          if (same > diff) side[v] ^= 1, cut += same - diff, improved = true;
        }
      }
    };
    optimize();
    if (cut > best) best = cut;
    for (int k = 0; k < kPerturb; ++k) {
      const int f = 1 + int(rng.next() % 3);
      for (int t = 0; t < f; ++t) {
        const int v = int(rng.next() % u64(n));
        int same = 0, diff = 0;
        for (int u : nbr[v]) (side[u] == side[v] ? same : diff)++;
        side[v] ^= 1, cut += same - diff;
      }
      optimize();
      if (cut > best) best = cut;
    }
  }
  return best;
}
class Solver {
  int n, m, cap, best;
  const std::vector<std::vector<int>> &adj;
  std::vector<char> in_u;
  std::vector<int> cnt0, cnt1;
  void dfs(int cur, int S, int EU) {
    int ub = cur + S + EU;
    if (cap < ub) ub = cap;
    if (ub <= best) return;
    if (EU == 0) {
      if (cur + S > best) best = cur + S;
      return;
    }
    int v = 0;
    while (!in_u[v]) ++v;
    in_u[v] = 0;
    int bd = 0;
    for (int u : adj[v])
      if (in_u[u]) ++bd;
    const int new_eu = EU - bd;
    const int new_s = S - std::max(cnt0[v], cnt1[v]);
    for (int s = 0; s < 2; ++s) {
      const int ncur = cur + (s == 0 ? cnt1[v] : cnt0[v]);
      int delta = 0;
      int *cs = s == 0 ? cnt0.data() : cnt1.data();
      for (int u : adj[v])
        if (in_u[u]) {
          const int before = std::max(cnt0[u], cnt1[u]);
          ++cs[u];
          delta += std::max(cnt0[u], cnt1[u]) - before;
        }
      dfs(ncur, new_s + delta, new_eu);
      for (int u : adj[v])
        if (in_u[u]) --cs[u];
    }
    in_u[v] = 1;
  }
public:
  Solver(int n_, const std::vector<std::vector<int>> &adj_) : n(n_), adj(adj_), in_u(n_, 1), cnt0(n_, 0), cnt1(n_, 0) {
    m = 0;
    for (auto &a : adj) m += int(a.size());
    m /= 2;
    cap = (n / 2) * (n - n / 2);
    best = local_search(n, adj);
  }
  int run() {
    if (n <= 1 || m == 0) return 0;
    in_u[0] = 0;
    for (int u : adj[0]) ++cnt0[u];
    const int d0 = int(adj[0].size());
    dfs(0, d0, m - d0);
    return best;
  }
};
}  // namespace max_cut_reference

inline int solve(int n, const std::vector<std::array<int, 2>> &es) {
  if (n == 0) return 0;
  std::vector<std::vector<int>> nbr(n);
  for (const auto &e : es) {
    const int a = e[0], b = e[1];
    assert(0 <= a && a < n && 0 <= b && b < n);
    if (a == b) continue;
    nbr[a].push_back(b);
    nbr[b].push_back(a);
  }
  for (int v = 0; v < n; ++v) {
    auto &a = nbr[v];
    std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end()), a.end());
  }
  max_cut_reference::Solver solver(n, nbr);
  return solver.run();
}
