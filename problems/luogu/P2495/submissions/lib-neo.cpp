// luogu-P2495 ([SDOI2011] 消耗战) を、NeoLibrary の骨格 Tree、O(1) の LCA、補助木 AuxiliaryTree で解く。
// クエリごとにキーの集合の補助木を組み、下から DP する。mn[v] を根 1 から v への道の辺の重みの最小とすると、
// v がキーなら dp[v] = mn[v]、そうでなければ dp[v] = min(mn[v], sum_{子 c} dp[c])。答えは補助木の根の dp。
// 補助木はキーをそのまま build に渡す (順不同)。
#include "pj.hpp"

#include <algorithm>
#include <array>
#include <climits>
#include <span>
#include <vector>

#include "neo/base/ds/tree/AuxiliaryTree.hpp"
#include "neo/base/ds/tree/LCA.hpp"
#include "neo/base/ds/tree/Tree.hpp"

int main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  std::vector<std::array<int, 2>> es(std::size_t(n > 0 ? n - 1 : 0));
  std::vector<int> eu(std::size_t(n > 0 ? n - 1 : 0)), ev(std::size_t(n > 0 ? n - 1 : 0));
  std::vector<long long> ew(std::size_t(n > 0 ? n - 1 : 0));
  for (int i = 0; i < n - 1; ++i) {
    must_scan(scanf("%d %d %lld", &eu[std::size_t(i)], &ev[std::size_t(i)], &ew[std::size_t(i)]), 3);
    --eu[std::size_t(i)], --ev[std::size_t(i)];
    es[std::size_t(i)]= {eu[std::size_t(i)], ev[std::size_t(i)]};
  }
  Tree t(n, es);
  LCA lca(t);
  AuxiliaryTree at(t, lca);
  // 辺の重みを子の頂点に載せ、根 (頂点 0) からの道の最小の辺 mn を出す。位置は親が先。
  std::vector<long long> wv(std::size_t(n), 0), mn(std::size_t(n), 0);
  for (int i = 0; i < n - 1; ++i) {
    const int u= eu[std::size_t(i)], v= ev[std::size_t(i)];
    wv[std::size_t(t.parent(u) == v ? u : v)]= ew[std::size_t(i)];
  }
  const long long INF= LLONG_MAX / 4;
  mn[0]= INF;  // 根より上は切れない
  for (int i = 1; i < n; ++i) {
    const int v= t.to_vertex(i);
    mn[std::size_t(v)]= std::min(mn[std::size_t(t.parent(v))], wv[std::size_t(v)]);
  }
  int m;
  must_scan(scanf("%d", &m), 1);
  std::vector<int> keys;
  std::vector<long long> acc;
  std::string out;
  for (int qi = 0; qi < m; ++qi) {
    int k;
    must_scan(scanf("%d", &k), 1);
    keys.resize(std::size_t(k));
    for (auto &v: keys) {
      must_scan(scanf("%d", &v), 1);
      --v;
    }
    auto r= at.build(keys);
    const int sz= int(r.size());
    acc.assign(std::size_t(sz), 0);
    long long ans= 0;
    for (int i= sz - 1; i >= 0; --i) {
      const int v= r.vertices[std::size_t(i)];
      const long long d= r.terminal[std::size_t(i)] >= 0 ? mn[std::size_t(v)] : std::min(mn[std::size_t(v)], acc[std::size_t(i)]);
      if (r.parent[std::size_t(i)] >= 0) acc[std::size_t(r.parent[std::size_t(i)])]+= d;
      else ans= d;
    }
    out+= std::to_string(ans), out+= '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);
  return 0;
}
