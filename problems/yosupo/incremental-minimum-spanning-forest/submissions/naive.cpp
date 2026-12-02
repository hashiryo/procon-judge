#include "pj.hpp"
// yosupo-incremental-minimum-spanning-forest の愚直解。
// 辺を足すたびに森を隣接リストで持ち、u から v への経路を DFS で探して、
// 経路上でいちばん重い辺を O(N) で見つける。全体で O(NM)。
// 経路の上の辺と入れ替えるか、新しい辺を捨てるかは問題文のとおり。
int main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<int> eu(m), ev(m), ew(m);
  for (int i = 0; i < m; ++i) must_scan(scanf("%d %d %d", &eu[i], &ev[i], &ew[i]), 3);
  vector<vector<pair<int, int>>> adj(n);  // (隣の頂点, 辺の番号)。生きた辺だけを入れる
  vector<int> stamp(n, -1), best_w(n), best_e(n), stk, ans(m);
  stk.reserve(n);
  // 辺 eid を x の隣接リストから外す。swap で詰めるので、見つかるまで走る。
  auto drop = [&](int x, int eid) {
    auto &a = adj[x];
    for (size_t j = 0; j < a.size(); ++j)
      if (a[j].second == eid) {
        a[j] = a.back();
        a.pop_back();
        return;
      }
  };
  for (int i = 0; i < m; ++i) {
    const int s = eu[i], t = ev[i], wi = ew[i];
    if (s == t) {  // 自己ループは必ず捨てる
      ans[i] = i;
      continue;
    }
    stk.clear();
    stamp[s] = i, best_w[s] = -1, best_e[s] = -1;
    stk.push_back(s);
    int fw = -1, fe = -1;
    while (!stk.empty() && fe < 0) {
      const int x = stk.back();
      stk.pop_back();
      for (const auto &[y, eid] : adj[x]) {
        const int cw = best_w[x] > ew[eid] ? best_w[x] : ew[eid];
        const int ce = best_w[x] > ew[eid] ? best_e[x] : eid;
        if (y == t) {
          fw = cw;
          fe = ce;
          break;
        }
        if (stamp[y] != i) {
          stamp[y] = i, best_w[y] = cw, best_e[y] = ce;
          stk.push_back(y);
        }
      }
    }
    if (fe < 0) {  // 別の成分どうしなので辺を足す
      adj[s].push_back({t, i}), adj[t].push_back({s, i});
      ans[i] = -1;
    } else if (wi > fw) {  // 新しい辺のほうが重いので捨てる
      ans[i] = i;
    } else {  // 経路でいちばん重い辺と入れ替える
      drop(eu[fe], fe), drop(ev[fe], fe);
      adj[s].push_back({t, i}), adj[t].push_back({s, i});
      ans[i] = fe;
    }
  }
  print_all(ans, ' ');
}
