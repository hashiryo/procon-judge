#include "pj.hpp"
// Prefix Sum of Polynomial (1 <= N <= 524288、g(n) = sum_(i < n) f(i)) の愚直解。
//
// 方式: g の値 g(k) = sum_(i < k) f(i) を k = 0..n で作り、n + 1 点 (0, 1, ..., n) の
// 値を Lagrange 補間して係数を求める。Q(x) = prod_{j=0}^{n} (x - j) を作り、各 k で
// Q / (x - k) を組立除法で割って足す。O(n^2)。
// 大きいケースは 10 秒に収まらず TLE する。
constexpr long long mod = 998244353;

static long long mod_pow(long long a, long long e) {
  long long r = 1;
  a %= mod;
  while (e) {
    if (e & 1) r = r * a % mod;
    a = a * a % mod;
    e >>= 1;
  }
  return r;
}

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<i64> f = read_ints(n);

  // g の値。y[k] = sum_(i < k) f(i)。f(i) は多項式 f の i での値なので、
  // 係数ではなく Horner 法で評価する。
  vector<i64> y(n + 1);
  y[0] = 0;
  for (int k = 1; k <= n; ++k) {
    long long v = 0;
    for (int i = n - 1; i >= 0; --i) v = (v * (k - 1) + f[i]) % mod;
    y[k] = (y[k - 1] + v) % mod;
  }

  // 階乗と逆階乗。
  vector<i64> fact(n + 2), invfact(n + 2);
  fact[0] = 1;
  for (int i = 1; i <= n + 1; ++i) fact[i] = fact[i - 1] * i % mod;
  invfact[n + 1] = mod_pow(fact[n + 1], mod - 2);
  for (int i = n + 1; i > 0; --i) invfact[i - 1] = invfact[i] * i % mod;

  // Q(x) = prod_{j=0}^{n} (x - j) の係数 (q[0] = 定数項)。
  vector<i64> q(n + 2), t(n + 2);
  q[0] = 1;
  int deg = 0;
  for (int j = 0; j <= n; ++j) {
    for (int i = 0; i <= deg + 1; ++i) t[i] = 0;
    for (int i = 0; i <= deg; ++i) {
      t[i + 1] = (t[i + 1] + q[i]) % mod;
      t[i] = (t[i] + mod - q[i] * j % mod) % mod;
    }
    ++deg;
    for (int i = 0; i <= deg; ++i) q[i] = t[i];
  }

  // P = sum_k y_k (-1)^(n-k) / (k! (n-k)!) Q / (x - k)。
  vector<i64> ans(n + 1, 0), b(n + 1);
  for (int k = 0; k <= n; ++k) {
    long long c = y[k] * invfact[k] % mod * invfact[n - k] % mod;
    if ((n - k) & 1) c = (mod - c) % mod;
    if (c == 0) continue;
    // 組立除法: Q = (x - k) b + Q(k)。Q(k) は 0 (k は根)。
    b[n] = q[n + 1];
    for (int i = n - 1; i >= 0; --i) b[i] = (q[i + 1] + k * b[i + 1]) % mod;
    for (int i = 0; i <= n; ++i) ans[i] = (ans[i] + c * b[i]) % mod;
  }

  print_all(ans, ' ');
}
