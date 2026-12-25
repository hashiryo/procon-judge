// arc133-f の愚直解。初期分布に、1 回の遷移 (x -> x-1 に x/N、x -> x+1 に 1 - x/N) を K 回掛ける。
// K が小さい入力でだけ使う。
#include <algorithm>
#include <cstdio>
#include <vector>

int main() {
  int n;
  unsigned long long k;
  if (scanf("%d %llu", &n, &k) != 2) return 1;
  constexpr long long MOD = 998244353;
  std::vector<long long> a(n + 1);
  for (long long &x : a)
    if (scanf("%lld", &x) != 1) return 1;
  auto power = [&](long long b, long long e) {
    long long r = 1;
    for (; e; e >>= 1, b = b * b % MOD)
      if (e & 1) r = r * b % MOD;
    return r;
  };
  const long long inv_total = power(1000000000 % MOD, MOD - 2);
  const long long inv_n = power(n, MOD - 2);
  std::vector<long long> cur(n + 1), nxt(n + 1);
  for (int i = 0; i <= n; ++i) cur[i] = a[i] % MOD * inv_total % MOD;
  for (unsigned long long step = 0; step < k; ++step) {
    std::fill(nxt.begin(), nxt.end(), 0);
    for (int x = 0; x <= n; ++x) {
      if (cur[x] == 0) continue;
      const long long down = x * inv_n % MOD;
      const long long up = (1 - down + MOD) % MOD;
      if (x > 0) nxt[x - 1] = (nxt[x - 1] + cur[x] * down) % MOD;
      if (x < n) nxt[x + 1] = (nxt[x + 1] + cur[x] * up) % MOD;
    }
    cur.swap(nxt);
  }
  for (int i = 0; i <= n; ++i) printf("%lld%c", cur[i], i == n ? '\n' : ' ');
}
