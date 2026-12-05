#pragma once
// 参照実装。NeoLibrary を include しない。階乗の表を 1 度だけ作り、すべてのフック長を掛けて 1 回の逆元で割る。
#include <algorithm>
#include <vector>

unsigned run(const vector<int> &rows) {
  static vector<unsigned> fact = {1};
  constexpr unsigned long long MOD = 998244353;
  int k = 0, n = 0, w = 0;
  for (int i = 0; i < (int)rows.size(); ++i) {
    const int r = rows[i];
    if (r == 0) continue;
    k = i + 1, n += r, w = max(w, r);
  }
  for (int v = (int)fact.size(); v <= n; ++v) fact.push_back((unsigned)(fact.back() * (unsigned long long)v % MOD));
  if (n == 0) return 1;
  vector<int> col(w, 0);
  for (int i = 0; i < k; ++i)
    for (int j = rows[i]; j--;) ++col[j];
  unsigned long long prod = 1;
  for (int i = 0; i < k; ++i) {
    const int ri = rows[i];
    for (int j = 0; j < ri; ++j) prod = prod * (unsigned long long)(ri - j + col[j] - i - 1) % MOD;
  }
  unsigned long long inv = 1, b = prod, e = MOD - 2;
  while (e) {
    if (e & 1) inv = inv * b % MOD;
    b = b * b % MOD, e >>= 1;
  }
  return (unsigned)(fact[n] * inv % MOD);
}
