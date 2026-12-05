// abc351-g の愚直解。各クエリのあとに根から f を下から計算し直す O(NQ)。
// 参照実装 (重い道と 1 次関数のセグメント木) とは別の考え方。p_i < i なので、添字の大きい順に回れば
// 子が先に決まる。小さい入力 (gen.py の seed 1000 以上) でだけ使う。
#include <cstdio>
#include <vector>

using namespace std;

static constexpr unsigned MOD = 998244353;

int main() {
  int n, q;
  if (scanf("%d %d", &n, &q) != 2) return 1;
  vector<int> par(n, -1);
  vector<vector<int>> ch(n);
  for (int i = 1; i < n; ++i) {
    int p;
    if (scanf("%d", &p) != 1) return 1;
    par[i] = p - 1;
    ch[par[i]].push_back(i);
  }
  vector<unsigned> a(n);
  for (auto &x : a)
    if (scanf("%u", &x) != 1) return 1;
  vector<unsigned> f(n, 0);
  for (int i = 0; i < q; ++i) {
    int v;
    unsigned x;
    if (scanf("%d %u", &v, &x) != 2) return 1;
    a[v - 1] = x;
    for (int u = n - 1; u >= 0; --u) {
      if (ch[u].empty()) {
        f[u] = a[u];
        continue;
      }
      unsigned long long prod = 1;
      for (int c : ch[u]) prod = prod * f[c] % MOD;
      f[u] = unsigned((a[u] + prod) % MOD);
    }
    printf("%u\n", f[0]);
  }
  return 0;
}
