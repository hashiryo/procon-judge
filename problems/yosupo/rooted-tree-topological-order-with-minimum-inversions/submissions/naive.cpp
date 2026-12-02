// Library Checker の tree/rooted_tree_topological_order_with_minimum_inversions
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc) の素朴解。
// sol には correct.cpp しか無いので書いた。
// 密度 c/d がいちばん大きい部分木を親の成分に併合していく (Sidney 分解) が、
// 併合する成分を毎回すべての成分から走査して選ぶので O(N^2)。
// 小さいケースでは正しく、N が大きいケースは TLE する。
#include "pj.hpp"

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<int> par(n, -1);
  for (int i = 1; i < n; i++) must_scan(scanf("%d", &par[i]), 1);
  vector<long long> c(n), d(n);
  for (auto& x : c) must_scan(scanf("%lld", &x), 1);
  for (auto& x : d) must_scan(scanf("%lld", &x), 1);

  vector<int> uf(n);
  for (int i = 0; i < n; i++) uf[i] = i;
  auto find = [&](auto rc, int x) -> int { return uf[x] == x ? x : uf[x] = rc(rc, uf[x]); };

  // 成分は鎖で持つ。head が上端、tail が下端、nxt が鎖の次の頂点。
  vector<int> head(n), tail(n), nxt(n, -1);
  for (int i = 0; i < n; i++) head[i] = tail[i] = i;
  vector<long long> sum_c = c, sum_d = d;

  for (int it = 0; it + 1 < n; it++) {
    int best = -1;
    for (int v = 0; v < n; v++) {
      if (v == 0 || find(find, v) != v) continue;
      if (best == -1) {
        best = v;
        continue;
      }
      bool v_empty = (sum_c[v] == 0 && sum_d[v] == 0);
      bool b_empty = (sum_c[best] == 0 && sum_d[best] == 0);
      bool v_greater;
      if (v_empty) {
        v_greater = false;
      } else if (b_empty) {
        v_greater = true;
      } else {
        v_greater = (__int128)sum_c[v] * sum_d[best] > (__int128)sum_c[best] * sum_d[v];
      }
      if (v_greater) best = v;
    }
    int v = best;
    int p = find(find, par[head[v]]);
    nxt[tail[p]] = head[v];
    tail[p] = tail[v];
    sum_c[p] += sum_c[v];
    sum_d[p] += sum_d[v];
    uf[v] = p;
  }

  vector<int> ord;
  for (int v = 0; v != -1; v = nxt[v]) ord.push_back(v);

  long long x = 0, sum_d_so_far = 0;
  for (int v : ord) {
    x += c[v] * sum_d_so_far;
    sum_d_so_far += d[v];
  }

  vector<long long> first = {x};
  print_all(first);
  print_all(ord, ' ');
}
