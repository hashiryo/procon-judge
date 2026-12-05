// luogu-P2495 ([SDOI2011] 消耗战) の期待出力を作る参照実装。submissions/hand.cpp と同じ手書きの補助木と DP を固定したもの。
// ライブラリは include しない (Library を直しても期待出力が変わらないように)。
// luogu-P2495 ([SDOI2011] 消耗战) を、手書きの補助木 (virtual tree) と DP で解く。Library を使わない。
// クエリごとにキーの集合を tin の順に並べ、隣り合う 2 頂点の LCA を足し、祖先のスタックで補助木を組む。
// mn[v] を根 1 から v への道の辺の重みの最小とすると、v がキーなら dp[v] = mn[v]、そうでなければ
// dp[v] = min(mn[v], sum_{子 c} dp[c])。答えは補助木の根の dp。LCA は二分探索。O((n + sum k) log n)。
#include <algorithm>
#include <array>
#include <climits>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace std;

static constexpr int LG = 18;  // 2^18 > 2.5 * 10^5

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<vector<pair<int, int>>> adj(n);  // (相手, 辺の番号)
  vector<int> eu(n - 1), ev(n - 1);
  vector<long long> ew(n - 1);
  for (int i = 0; i < n - 1; ++i) {
    int u, v;
    long long w;
    if (scanf("%d %d %lld", &u, &v, &w) != 3) return 1;
    --u, --v;
    eu[i] = u, ev[i] = v, ew[i] = w;
    adj[u].push_back({v, i});
    adj[v].push_back({u, i});
  }

  // 反復の DFS (根は 0)。tin/tout で部分木の区間、dep で深さ、par で親、wv は親への辺の重み。
  vector<int> par(n, -1), dep(n, 0), tin(n), tout(n), it(n, 0);
  vector<long long> wv(n, 0);
  vector<int> st;
  st.push_back(0);
  par[0] = 0;
  int timer = 0;
  tin[0] = timer++;
  while (!st.empty()) {
    const int v = st.back();
    if (it[v] < int(adj[v].size())) {
      const auto [u, e] = adj[v][it[v]++];
      if (u == par[v]) continue;
      par[u] = v;
      dep[u] = dep[v] + 1;
      wv[u] = ew[e];
      tin[u] = timer++;
      st.push_back(u);
    } else {
      tout[v] = timer;
      st.pop_back();
    }
  }

  // 根 1 からの道の辺の重みの最小。tin の順は親が先なので、その順に配る。
  const long long INF = LLONG_MAX / 4;
  vector<long long> mn(n, 0);
  vector<int> by_tin(n);
  for (int v = 0; v < n; ++v) by_tin[tin[v]] = v;
  mn[0] = INF;
  for (int i = 1; i < n; ++i) {
    const int v = by_tin[i];
    mn[v] = min(mn[par[v]], wv[v]);
  }

  // 二分探索の祖先表。
  vector<array<int, LG>> up(n);
  for (int v = 0; v < n; ++v) up[v][0] = par[v];
  for (int k = 1; k < LG; ++k)
    for (int v = 0; v < n; ++v) up[v][k] = up[up[v][k - 1]][k - 1];
  auto lca = [&](int u, int v) {
    if (dep[u] < dep[v]) swap(u, v);
    const int d = dep[u] - dep[v];
    for (int k = 0; k < LG; ++k)
      if (d >> k & 1) u = up[u][k];
    if (u == v) return u;
    for (int k = LG - 1; k >= 0; --k)
      if (up[u][k] != up[v][k]) u = up[u][k], v = up[v][k];
    return up[u][0];
  };
  auto is_anc = [&](int u, int v) { return tin[u] <= tin[v] && tout[v] <= tout[u]; };

  int m;
  if (scanf("%d", &m) != 1) return 1;
  vector<char> is_key(n, 0);
  vector<int> keys, all, stk, pidx;
  vector<long long> acc;
  string out;
  for (int qi = 0; qi < m; ++qi) {
    int k;
    if (scanf("%d", &k) != 1) return 1;
    keys.resize(k);
    for (auto &v : keys) {
      if (scanf("%d", &v) != 1) return 1;
      --v;
      is_key[v] = 1;
    }
    // キーを tin の順に並べ、隣り合う 2 頂点の LCA を足す。
    sort(keys.begin(), keys.end(), [&](int x, int y) { return tin[x] < tin[y]; });
    all = keys;
    for (int i = 0; i + 1 < k; ++i) all.push_back(lca(keys[i], keys[i + 1]));
    sort(all.begin(), all.end(), [&](int x, int y) { return tin[x] < tin[y]; });
    all.erase(unique(all.begin(), all.end()), all.end());
    const int sz = int(all.size());
    // 祖先のスタックで補助木の親を決める。pidx[i] は all[i] の親の添字。
    pidx.assign(sz, -1);
    stk.clear();
    for (int i = 0; i < sz; ++i) {
      while (!stk.empty() && !is_anc(all[stk.back()], all[i])) stk.pop_back();
      pidx[i] = stk.empty() ? -1 : stk.back();
      stk.push_back(i);
    }
    // DP。キーなら mn で切る (根側につないだままにしない)。
    acc.assign(sz, 0);
    long long ans = 0;
    for (int i = sz - 1; i >= 0; --i) {
      const int v = all[i];
      const long long d = is_key[v] ? mn[v] : min(mn[v], acc[i]);
      if (pidx[i] >= 0) acc[pidx[i]] += d;
      else ans = d;
    }
    out += to_string(ans), out += '\n';
    for (const int v : keys) is_key[v] = 0;
  }
  fwrite(out.data(), 1, out.size(), stdout);
  return 0;
}
