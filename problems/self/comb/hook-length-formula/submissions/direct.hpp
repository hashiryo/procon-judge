#pragma once
// 手書きの提出。NeoLibrary は使わない。列ごとの高さを数えてフック長を全部掛け、1 回の逆元で割る。
// 階乗は呼び出しをまたいで静的の表に貯める。部品 (呼ぶたびに Factorial を組み直す) と比べるためのもの。
#include <algorithm>
#include <vector>

unsigned run(const vector<int> &rows) {
  static vector<unsigned> fact = {1};
  constexpr unsigned long long MOD = 998244353;
  int k = (int)rows.size();
  while (k > 0 && rows[k - 1] == 0) --k;
  int n = 0, w = 0;
  for (int i = 0; i < k; ++i) n += rows[i], w = max(w, rows[i]);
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
