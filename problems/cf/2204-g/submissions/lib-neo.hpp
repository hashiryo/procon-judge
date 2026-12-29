#pragma once
// NeoLibrary の reeds_sloane と linear_recurrence を使う。
// 経路は、行ごとの区間の列 (1 行目の区間は列 1 を含み、隣り合う行の区間は交わる) と 1 対 1 に対応する。
// 次の行の区間 [l, r] につながる前の行の区間の数は、全体 - (右端が l より左) - (左端が r より右) になる。
// そこで状態は A[x] (右端が x より左の区間の数)、B[y] (左端が y より右の区間の数)、総数 T で足り、1 行を O(m) で進められる。
// 答え (長さ n 以下の列の数) は 2m + 2 個の値の線形な遷移に従うので、合成数の法でも長さ 2m + 2 以下の線形漸化式を持つ。
// 2(2m + 2) 項を作り、reeds_sloane で漸化式を求めて、linear_recurrence で n 番目へ飛ぶ。
#include <algorithm>
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/algo/compute/poly/reeds_sloane.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

struct Solver {
  const int n, m;
  const u32 mod;
  u32 ans = 0;
  Solver(int n, int m, u32 mod) : n(n), m(m), mod(mod) {}

  void run() {
    vector<u64> A(m + 1), B(m + 1), h(m + 1), g(m + 1);
    for (int x = 1; x <= m; ++x) A[x] = (x - 1) % mod;
    u64 T = m % mod, sum = T;
    vector<u32> S = {u32(sum)};
    const int len = 4 * m + 4;
    while ((int)S.size() < min(n, len)) {
      // h[r] と g[l] は、次の行で右端が r の区間と左端が l の区間の数。
      u64 sa = 0, sb = 0;
      for (int r = 1; r <= m; ++r) {
        sa = (sa + A[r]) % mod;
        h[r] = (r * ((T + mod - B[r]) % mod) + mod - sa) % mod;
      }
      for (int l = m; l >= 1; --l) {
        sb = (sb + B[l]) % mod;
        g[l] = ((m - l + 1) * ((T + mod - A[l]) % mod) + mod - sb) % mod;
      }
      u64 acc = 0;
      for (int x = 1; x <= m; ++x) A[x] = acc, acc = (acc + h[x]) % mod;
      T = acc, acc = 0;
      for (int y = m; y >= 1; --y) B[y] = acc, acc = (acc + g[y]) % mod;
      sum = (sum + T) % mod;
      S.push_back(sum);
    }
    if (n <= (int)S.size()) {
      ans = S[n - 1];
      return;
    }
    const vector<u32> c = reeds_sloane(S, mod);
    if (c.empty()) return;
    using Z = ZMod<0>;
    Z::set_mod(mod);
    const vector<Z> cz(c.begin(), c.end()), a(S.begin(), S.begin() + c.size());
    ans = linear_recurrence(cz, a, n - 1).val();
  }

  u32 answer() const { return ans; }
};
