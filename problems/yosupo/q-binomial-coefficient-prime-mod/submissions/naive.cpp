#include "pj.hpp"
// 愚直解: q 二項係数を q-Lucas の定理で求める。q の位数を d とすると
//   C(n,k)_q = C(⌊n/d⌋, ⌊k/d⌋) * C(n mod d, k mod d)_q
// で、右の小さい方は 1 <= j < d で q^j - 1 が 0 にならないので、積の形
//   C(r,s)_q = (q;q)_r / ((q;q)_s (q;q)_{r-s}),  (q;q)_t = Π_{j=1}^t (q^j - 1)
// で書ける。左は通常の二項係数。q が max_n までに 1 に戻らないときは、そのまま
// 積の形で C(n,k)_q = (q;q)_n / ((q;q)_k (q;q)_{n-k}) を使う。
// q = 0 のときは定義から 0 <= k <= n なら 1。q = 1 は通常の二項係数になる。
// Library Checker の sol に naive が無いので、ここで書いた。NTT も fps も使わない。
#include <memory>

static u32 mod_pow(u64 b, u64 e, u32 m) {
  u64 r = 1 % m;
  b %= m;
  while (e) {
    if (e & 1) r = r * b % m;
    b = b * b % m, e >>= 1;
  }
  return (u32)r;
}

signed main() {
  FastScanner in;
  const u32 t = (u32)in.next_int(), m = (u32)in.next_int(), q = (u32)in.next_int();
  vector<pair<u32, u32>> qs(t);
  u32 max_n = 0;
  for (auto &[n, k] : qs) {
    n = (u32)in.next_int(), k = (u32)in.next_int();
    max_n = std::max(max_n, n);
  }
  vector<u32> ans(t, 0);

  if (q == 0) {
    for (u32 i = 0; i < t; ++i) ans[i] = (qs[i].second <= qs[i].first) ? 1u : 0u;
    print_all(ans);
    return 0;
  }

  // q の位数 d。max_n までに 1 に戻らなければ 0 のまま。
  u32 d = (q == 1) ? 1 : 0;
  if (d == 0) {
    u64 p = 1;
    for (u32 i = 1; i <= max_n; ++i) {
      p = p * q % m;
      if (p == 1) {
        d = i;
        break;
      }
    }
  }

  // (q;q)_t の表。d = 0 のときは t = max_n まで、そうでなければ t = d-1 まで。
  const u32 lim = (d == 0) ? max_n : d - 1;
  vector<u32> qq(lim + 1), iqq(lim + 1);
  qq[0] = 1;
  u64 p = 1;  // p = q^i
  for (u32 i = 1; i <= lim; ++i) {
    p = p * q % m;
    qq[i] = (u32)((u64)qq[i - 1] * ((p + m - 1) % m) % m);
  }
  // 後ろから 1/(q^j - 1) を掛けて逆表を作る。p は q^lim から q の逆元で戻す。
  iqq[lim] = mod_pow(qq[lim], m - 2, m);
  const u32 qinv = mod_pow(q, m - 2, m);
  for (u32 i = lim; i >= 1; --i) {
    iqq[i - 1] = (u32)((u64)iqq[i] * ((p + m - 1) % m) % m);
    p = p * qinv % m;
  }

  // 通常の二項係数は d で割った先までで足りる (d = 0 のときは使わない)。
  const u32 big = (d == 0 || d > max_n) ? 0 : max_n / d;
  vector<u32> fact(big + 1, 1), invfact(big + 1, 1);
  for (u32 i = 1; i <= big; ++i) fact[i] = (u32)((u64)fact[i - 1] * i % m);
  invfact[big] = mod_pow(fact[big], m - 2, m);
  for (u32 i = big; i >= 1; --i) invfact[i - 1] = (u32)((u64)invfact[i] * i % m);
  auto binom = [&](u32 n, u32 k) -> u32 {
    if (k > n) return 0;
    return (u32)((u64)fact[n] * invfact[k] % m * invfact[n - k] % m);
  };

  for (u32 i = 0; i < t; ++i) {
    const auto [n, k] = qs[i];
    if (k > n) continue;
    if (d == 0) {
      ans[i] = (u32)((u64)qq[n] * iqq[k] % m * iqq[n - k] % m);
    } else {
      const u32 r = n % d, s = k % d;
      if (s > r) continue;
      ans[i] = (u32)((u64)binom(n / d, k / d) * qq[r] % m * iqq[s] % m * iqq[r - s] % m);
    }
  }
  print_all(ans);
}
