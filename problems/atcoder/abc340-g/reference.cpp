// abc340-g (Leaf Color) の期待出力を作る参照実装。submissions/hand.cpp と同じ手書きの補助木と DP を固定したもの。
// ライブラリは include しない (Library を直しても期待出力が変わらないように)。
// ABC340 G (Leaf Color) を、手書きの補助木 (virtual tree) と DP で解く。Library を使わない。
// 色 c の頂点の集合 S_c について、S_c とその LCA を足した補助木を作り、下から DP する。
// v を上端にした連結な頂点集合のうち、葉がすべて色 c のものを数える。
// 補助木の頂点 v で、子の枝は「取らない」「v 側から取る (c の頂点なら 1 頂点だけでもよい)」の
// どれかで、g[v] を枝の選び方の積、s[v] を「ちょうど 1 本の枝を取る」選び方の和とする。
// S の上端が v のとき、枝が 2 本以上なら v は内点でよい。1 本なら v も葉になるので色 c が要る。
// 1 頂点の集合は別に N 通り。O(N log N)。
#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

using namespace std;

static constexpr unsigned MOD = 998244353;
static constexpr int LG = 18;  // 2^18 > 2 * 10^5

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<int> a(n);
  for (auto &x : a)
    if (scanf("%d", &x) != 1) return 1;
  vector<vector<int>> adj(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    if (scanf("%d %d", &u, &v) != 2) return 1;
    --u, --v;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }

  // 反復の DFS (根は 0)。tin/tout で部分木の区間、dep で深さ、par で親。
  vector<int> par(n, -1), dep(n, 0), tin(n), tout(n), it(n, 0);
  vector<int> st;
  st.push_back(0);
  par[0] = 0;
  int timer = 0;
  tin[0] = timer++;
  while (!st.empty()) {
    const int v = st.back();
    if (it[v] < int(adj[v].size())) {
      const int u = adj[v][it[v]++];
      if (u == par[v]) continue;
      par[u] = v;
      dep[u] = dep[v] + 1;
      tin[u] = timer++;
      st.push_back(u);
    } else {
      tout[v] = timer;
      st.pop_back();
    }
  }

  // 二分探索の祖先表。
  vector<array<int, LG>> up(n);
  for (int v = 0; v < n; ++v) up[v][0] = par[v] < 0 ? v : par[v];
  for (int k = 1; k < LG; ++k)
    for (int v = 0; v < n; ++v) up[v][k] = up[up[v][k - 1]][k - 1];
  auto lca = [&](int u, int v) {
    if (dep[u] < dep[v]) swap(u, v);
    int d = dep[u] - dep[v];
    for (int k = 0; k < LG; ++k)
      if (d >> k & 1) u = up[u][k];
    if (u == v) return u;
    for (int k = LG - 1; k >= 0; --k)
      if (up[u][k] != up[v][k]) u = up[u][k], v = up[v][k];
    return up[u][0];
  };
  auto is_anc = [&](int u, int v) { return tin[u] <= tin[v] && tout[v] <= tout[u]; };

  // 色ごとの頂点。色 c の頂点を tin の順に並べる。
  vector<vector<int>> bucket(n + 1);
  for (int v = 0; v < n; ++v) bucket[a[v]].push_back(v);
  for (int c = 1; c <= n; ++c)
    if (bucket[c].size() >= 2) sort(bucket[c].begin(), bucket[c].end(), [&](int x, int y) { return tin[x] < tin[y]; });

  vector<int> all, kids, g, s, stk;
  unsigned long long ans = n;  // 1 頂点の集合
  for (int c = 1; c <= n; ++c) {
    auto &b = bucket[c];
    if (b.size() < 2) continue;
    // 補助木の頂点: S_c と、隣り合う 2 頂点の LCA。
    all = b;
    for (size_t i = 0; i + 1 < b.size(); ++i) all.push_back(lca(b[i], b[i + 1]));
    sort(all.begin(), all.end(), [&](int x, int y) { return tin[x] < tin[y]; });
    all.erase(unique(all.begin(), all.end()), all.end());
    // 位置の順に見て、祖先のスタックの上を親にする。
    const int sz = int(all.size());
    kids.assign(sz, -1);
    stk.clear();
    for (int i = 0; i < sz; ++i) {
      while (!stk.empty() && !is_anc(all[stk.back()], all[i])) stk.pop_back();
      kids[i] = stk.empty() ? -1 : stk.back();
      stk.push_back(i);
    }
    // DP。g[i] は枝の選び方の積、s[i] はちょうど 1 本の枝を取る選び方の和。
    g.assign(sz, 1);
    s.assign(sz, 0);
    for (int i = sz - 1; i >= 0; --i) {
      const unsigned gi = g[i], si = s[i];
      const bool marked = a[all[i]] == c;
      unsigned contrib = gi + MOD - 1;  // 枝が 2 本以上
      if (!marked) contrib = (contrib + MOD - si) % MOD;  // 1 本だけなら上端も葉になる
      ans += contrib;
      if (kids[i] >= 0) {
        const unsigned f = (gi + (marked ? 1u : 0u)) % MOD;  // 枝を取り、上端に付ける
        g[kids[i]] = (unsigned)((unsigned long long)g[kids[i]] * f % MOD);
        s[kids[i]] = (unsigned)((s[kids[i]] + f + MOD - 1) % MOD);
      }
    }
  }
  printf("%u\n", unsigned(ans % MOD));
  return 0;
}
