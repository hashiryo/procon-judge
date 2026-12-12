#pragma once
#include <cmath>
#include <vector>
// 比べ相手の参照実装。ライブラリは読まない。μ(1..63) を線形篩で作り、x 以下の累乗数の個数を
//   1 - Σ_{j >= 2} μ(j) (⌊x^{1/j}⌋ - 1)
// で出す。k 乗根は浮動小数点で初期値を当ててから、128 bit の積で整数の範囲を直す。
// K 番目の累乗数は K^2 以下なので、[1, K^2] を二分探索する。
namespace yuki1666_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline const std::vector<int>& mobius() {
  static const std::vector<int> mu = [] {
    constexpr int N = 63;
    std::vector<int> m(N + 1), primes;
    std::vector<char> composite(N + 1);
    m[1] = 1;
    for (int i = 2; i <= N; ++i) {
      if (!composite[i]) primes.push_back(i), m[i] = -1;
      for (int p : primes) {
        if (i * p > N) break;
        composite[i * p] = 1;
        if (i % p == 0) {
          m[i * p] = 0;
          break;
        }
        m[i * p] = -m[i];
      }
    }
    return m;
  }();
  return mu;
}

// x^k > a か。x < 2^32、k <= 63 で、途中で a を超えたら止める。
inline bool pow_gt(u64 x, int k, u64 a) {
  u128 v = 1;
  for (int i = 0; i < k; ++i) {
    v *= x;
    if (v > a) return true;
  }
  return false;
}

// ⌊a^{1/k}⌋。1 <= a < 2^64、2 <= k <= 63。
inline u64 iroot(u64 a, int k) {
  if (a <= 1) return a;
  u64 r = k == 2 ? (u64)std::sqrt((double)a) : (u64)std::pow((double)a, 1.0 / (double)k);
  if (r > 0xffffffffull) r = 0xffffffffull;  // 2 乗の頭打ち (k = 2 でも a < 2^64 なら十分)
  while (r > 0 && pow_gt(r, k, a)) --r;
  while (!pow_gt(r + 1, k, a)) ++r;
  return r;
}
}

inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ks) {
  const auto& mu = yuki1666_ref::mobius();
  int js[64], sg[64], nj = 0;
  for (int j = 2; j <= 63; ++j)
    if (mu[j]) js[nj] = j, sg[nj] = mu[j], ++nj;
  const auto count = [&](unsigned long long x) {
    unsigned long long c = 1;
    for (int i = 0; i < nj; ++i) {
      const unsigned long long d = yuki1666_ref::iroot(x, js[i]) - 1;
      if (sg[i] > 0) c -= d;
      else c += d;
    }
    return c;
  };
  std::vector<unsigned long long> r;
  r.reserve(ks.size());
  for (auto k : ks) {
    unsigned long long lo = 1, hi = k * k;
    while (lo < hi) {
      const unsigned long long mid = lo + (hi - lo) / 2;
      if (count(mid) >= k) hi = mid;
      else lo = mid + 1;
    }
    r.push_back(lo);
  }
  return r;
}
