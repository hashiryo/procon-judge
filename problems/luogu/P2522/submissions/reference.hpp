#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。μ の線形篩を前計算し、その累積和で包除を回す。
// G(X, Y) = #{1 <= x <= X, 1 <= y <= Y, gcd(x, y) = 1} = Σ_{d <= min(X, Y)} μ(d) ⌊X/d⌋ ⌊Y/d⌋ を、
// ⌊X/d⌋ と ⌊Y/d⌋ が両方変わらない区間ごとにまとめる。
// 各問の答えは G(⌊b/k⌋, ⌊d/k⌋) - G(⌊(a-1)/k⌋, ⌊d/k⌋) - G(⌊b/k⌋, ⌊(c-1)/k⌋) + G(⌊(a-1)/k⌋, ⌊(c-1)/k⌋)。
namespace luogu_p2522_internal {
using u64 = unsigned long long;
using i64 = long long;

// M[x] = Σ_{k <= x} μ(k) の表 (x = 0..N)。
inline std::vector<int> mertens_table(int N) {
  std::vector<int> mu(N + 1), primes;
  std::vector<char> comp(N + 1, 0);
  if (N >= 1) mu[1] = 1;
  for (int i = 2; i <= N; ++i) {
    if (!comp[i]) primes.push_back(i), mu[i] = -1;
    for (int p : primes) {
      const long long v = (long long)i * p;
      if (v > N) break;
      comp[v] = 1;
      if (i % p == 0) {
        mu[v] = 0;
        break;
      }
      mu[v] = -mu[i];
    }
  }
  for (int i = 1; i <= N; ++i) mu[i] += mu[i - 1];
  return mu;
}

inline u64 coprime_pairs(u64 X, u64 Y, const std::vector<int> &M) {
  const u64 lim = X < Y ? X : Y;
  i64 ans = 0;
  for (u64 l = 1, r; l <= lim; l = r + 1) {
    const u64 qx = X / l, qy = Y / l;
    r = std::min(X / qx, Y / qy);
    ans += (i64)(M[r] - M[l - 1]) * (i64)(qx * qy);
  }
  return (u64)ans;
}
}  // namespace luogu_p2522_internal

inline std::vector<unsigned long long> run(
    const std::vector<std::array<unsigned long long, 5>> &qs) {
  using namespace luogu_p2522_internal;
  u64 L = 1;
  for (const auto &q : qs) L = std::max({L, q[1], q[3]});
  const std::vector<int> M = mertens_table((int)L);

  std::vector<u64> res(qs.size());
  for (std::size_t i = 0; i < qs.size(); ++i) {
    const u64 a = qs[i][0], b = qs[i][1], c = qs[i][2], d = qs[i][3], k = qs[i][4];
    const u64 v = coprime_pairs(b / k, d / k, M) - coprime_pairs((a - 1) / k, d / k, M)
                  - coprime_pairs(b / k, (c - 1) / k, M)
                  + coprime_pairs((a - 1) / k, (c - 1) / k, M);
    res[i] = v;
  }
  return res;
}
