#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 状態 (A[1..m], B[1..m], T, 和) を 1 行進める遷移を、単位ベクトルに当てて行列にし、繰り返し二乗で n - 1 行進める。
#include <algorithm>

struct Solver {
  const int n, m;
  const u64 mod;
  u32 ans = 0;
  Solver(int n, int m, u32 mod) : n(n), m(m), mod(mod) {}

  vector<u64> step(const vector<u64> &v) const {
    const u64 T = v[2 * m];
    vector<u64> res(2 * m + 2, 0);
    u64 sa = 0, sb = 0, total = 0;
    for (int r = 0; r < m; ++r) {
      // res[x] (x < m) は右端が列 x + 1 より左の区間の数なので、右端が x + 1 より前の区間を足していく。
      res[r] = total;
      sa = (sa + v[r]) % mod;
      total = (total + (u64)(r + 1) * ((T + mod - v[m + r]) % mod) + mod - sa) % mod;
    }
    u64 right = 0;
    for (int l = m - 1; l >= 0; --l) {
      res[m + l] = right;
      sb = (sb + v[m + l]) % mod;
      right = (right + (u64)(m - l) * ((T + mod - v[l]) % mod) + mod - sb) % mod;
    }
    res[2 * m] = total;
    res[2 * m + 1] = (v[2 * m + 1] + total) % mod;
    return res;
  }

  void run() {
    const int d = 2 * m + 2;
    vector<u64> v(d, 0), P(d * d), Q(d * d), w(d);
    for (int x = 0; x < m; ++x) v[x] = x % mod;
    v[2 * m] = v[2 * m + 1] = m % mod;
    for (int j = 0; j < d; ++j) {
      vector<u64> e(d, 0);
      e[j] = 1 % mod;
      const vector<u64> col = step(e);
      for (int i = 0; i < d; ++i) P[i * d + j] = col[i];
    }
    for (int rest = n - 1; rest; rest >>= 1) {
      if (rest & 1) {
        for (int i = 0; i < d; ++i) {
          u64 sum = 0;
          for (int k = 0; k < d; ++k) {
            sum += P[i * d + k] * v[k];
            if ((k & 15) == 15) sum %= mod;
          }
          w[i] = sum % mod;
        }
        v = w;
      }
      if (rest == 1) break;
      vector<u64> row(d);
      for (int i = 0; i < d; ++i) {
        fill(row.begin(), row.end(), 0);
        for (int k = 0; k < d; ++k) {
          const u64 a = P[i * d + k];
          for (int j = 0; j < d; ++j) row[j] += a * P[k * d + j];
          if ((k & 15) == 15)
            for (int j = 0; j < d; ++j) row[j] %= mod;
        }
        for (int j = 0; j < d; ++j) Q[i * d + j] = row[j] % mod;
      }
      P = Q;
    }
    ans = v[2 * m + 1];
  }

  u32 answer() const { return ans; }
};
