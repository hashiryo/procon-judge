// codechef-TREEBAL の愚直解。根からの距離 d_v を -M から M まで全部試す木の DP。
// 葉はすべて同じ距離 S にし、辺の費用 X_e = d_child - d_parent の費用 D_e |X_e - C_e| を
// 足す。S を全部試して最小を取る。PiecewiseLinearConvex を使わないので別の考え方。
// 小さいときだけ使う (N <= 6、C <= 5、D <= 3 の入力を出す決まり)。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

int main() {
  int t;
  if (scanf("%d", &t) != 1) return 1;
  const long long INF = 1LL << 60;
  while (t--) {
    int n;
    if (scanf("%d", &n) != 1) return 1;
    std::vector<std::vector<std::pair<int, int>>> adj(n);  // (相手, 辺の番号)
    std::vector<long long> C(std::max(0, n - 1)), D(std::max(0, n - 1));
    for (int i = 0; i < n - 1; ++i) {
      int u, v;
      if (scanf("%d %d %lld %lld", &u, &v, &C[i], &D[i]) != 4) return 1;
      --u, --v;
      adj[u].push_back({v, i});
      adj[v].push_back({u, i});
    }
    if (n == 1) {
      printf("0\n");
      continue;
    }
    long long sum_c = 0, sum_d = 0;
    for (auto x : C) sum_c += x;
    for (auto x : D) sum_d += x;
    const long long M = 3 * (sum_c + sum_d);
    const int R = static_cast<int>(2 * M + 1);
    // 根から訪問順を作る。
    std::vector<int> order, par(n, -2);
    order.push_back(0);
    par[0] = -1;
    for (int i = 0; i < static_cast<int>(order.size()); ++i) {
      const int v = order[i];
      for (auto [u, e] : adj[v]) {
        if (u == par[v]) continue;
        par[u] = v;
        order.push_back(u);
      }
    }
    std::vector<char> is_leaf(n, true);
    for (int i = 1; i < n; ++i) is_leaf[par[order[i]]] = false;
    // 距離 S に葉をそろえたときの DP。f[v][j] は d_v = j - M のときの部分木の最小費用。
    std::vector<std::vector<long long>> f(n);
    std::vector<long long> pref(R), suf(R), cur(R);
    auto run = [&](long long S) {
      for (int oi = n - 1; oi >= 0; --oi) {
        const int v = order[oi];
        if (is_leaf[v]) {
          f[v].assign(R, INF);
          f[v][static_cast<int>(S + M)] = 0;
          continue;
        }
        cur.assign(R, 0);
        for (auto [u, e] : adj[v]) {
          if (u == par[v]) continue;
          const std::vector<long long>& fu = f[u];
          pref[0] = fu[0] >= INF ? INF : fu[0] + D[e] * M;
          for (int i = 1; i < R; ++i)
            pref[i] = std::min(pref[i - 1], fu[i] >= INF ? INF : fu[i] - D[e] * (i - M));
          suf[R - 1] = fu[R - 1] >= INF ? INF : fu[R - 1] + D[e] * (M);
          for (int i = R - 2; i >= 0; --i)
            suf[i] = std::min(suf[i + 1], fu[i] >= INF ? INF : fu[i] + D[e] * (i - M));
          for (int di = 0; di < R; ++di) {
            const long long d = di - M;
            const long long p = d + C[e];
            long long h;
            if (p < -M) {
              h = fu[0] >= INF ? INF : fu[0] + D[e] * (-M - p);
            } else if (p > M) {
              h = fu[R - 1] >= INF ? INF : fu[R - 1] + D[e] * (p - M);
            } else {
              const int pi = static_cast<int>(p + M);
              const long long a = pref[pi] >= INF ? INF : D[e] * p + pref[pi];
              const long long b = suf[pi] >= INF ? INF : -D[e] * p + suf[pi];
              h = std::min(a, b);
            }
            if (h >= INF || cur[di] >= INF)
              cur[di] = INF;
            else
              cur[di] = std::min(INF, cur[di] + h);
          }
        }
        f[v].swap(cur);
      }
    };
    long long ans = INF, best_s = 0;
    for (long long S = -M; S <= M; ++S) {
      run(S);
      for (int j = 0; j < R; ++j)
        if (f[0][j] < ans) ans = f[0][j], best_s = S;
    }
    run(best_s);
    long long root_best = INF, root_arg = 0;
    for (int j = 0; j < R; ++j)
      if (f[0][j] < root_best) root_best = f[0][j], root_arg = j - M;
    std::vector<long long> X(n - 1);
    std::vector<std::pair<int, long long>> st;
    st.push_back({0, root_arg});
    while (!st.empty()) {
      auto [v, d] = st.back();
      st.pop_back();
      for (auto [u, e] : adj[v]) {
        if (u == par[v]) continue;
        long long best = INF, best_d = 0;
        for (int i = 0; i < R; ++i) {
          if (f[u][i] >= INF) continue;
          const long long dd = i - M;
          const long long cand = f[u][i] + D[e] * std::llabs((dd - d) - C[e]);
          if (cand < best) best = cand, best_d = dd;
        }
        X[e] = best_d - d;
        st.push_back({u, best_d});
      }
    }
    printf("%lld\n", ans);
    for (int i = 0; i < n - 1; ++i) printf("%lld\n", X[i]);
  }
}
