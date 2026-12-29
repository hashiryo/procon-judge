#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// M を素因数の冪 p^e に分け、法 p^e で K 本の方程式 Σ_j c_j a_{K+i-1-j} = a_{K+i} を掃き出して解き、次の項を中国剰余定理でまとめる。
// 掃き出しは、残りの部分行列で p の指数が最小の要素を要にして、行と列の両方を消す (列の操作は変数の置き換えとして覚える)。
#include <algorithm>

struct Solver {
  const vector<Case> &cases;
  vector<u32> ans;
  Solver(const vector<Case> &cases) : cases(cases) {}

  static u64 inverse(u64 a, u64 m) {
    long long g = m, x = 0, u = a % m, y = 1;
    while (u) {
      const long long q = g / u;
      g -= q * u, swap(g, u);
      x -= q * y, swap(x, y);
    }
    return (x % (long long)m + m) % m;
  }

  static u64 next_term(const vector<u32> &a, u64 p, u64 q) {
    const int k = a.size() / 2;
    vector<vector<u64>> A(k, vector<u64>(k)), V(k, vector<u64>(k, 0));
    vector<u64> b(k);
    for (int i = 0; i < k; ++i) {
      for (int j = 0; j < k; ++j) A[i][j] = a[k + i - 1 - j] % q;
      b[i] = a[k + i] % q;
      V[i][i] = 1 % q;
    }
    int rank = 0;
    for (int s = 0; s < k; ++s, ++rank) {
      // 今の最小の p^v で割り切れない要素だけが、より小さい指数を持つ。
      u64 pv = q;
      int br = -1, bc = -1;
      for (int r = s; r < k && pv > 1; ++r)
        for (int c = s; c < k && pv > 1; ++c)
          if (A[r][c] % pv) {
            pv = 1;
            for (u64 x = A[r][c]; x % p == 0; x /= p) pv *= p;
            br = r, bc = c;
          }
      if (br < 0) break;
      swap(A[s], A[br]), swap(b[s], b[br]);
      for (auto &row : A) swap(row[s], row[bc]);
      for (auto &row : V) swap(row[s], row[bc]);
      const u64 uinv = inverse(A[s][s] / pv, q);
      for (int r = s + 1; r < k; ++r) {
        const u64 f = A[r][s] / pv * uinv % q;
        if (!f) continue;
        for (int c = s; c < k; ++c) A[r][c] = (A[r][c] + (q - f) * A[s][c]) % q;
        b[r] = (b[r] + (q - f) * b[s]) % q;
      }
      for (int c = s + 1; c < k; ++c) {
        const u64 f = A[s][c] / pv * uinv % q;
        if (!f) continue;
        for (int r = s; r < k; ++r) A[r][c] = (A[r][c] + (q - f) * A[r][s]) % q;
        for (int r = 0; r < k; ++r) V[r][c] = (V[r][c] + (q - f) * V[r][s]) % q;
      }
    }
    vector<u64> y(k, 0), x(k, 0);
    for (int s = 0; s < rank; ++s) {
      u64 pv = 1;
      for (u64 x = A[s][s]; x % p == 0; x /= p) pv *= p;
      y[s] = b[s] / pv * inverse(A[s][s] / pv, q) % q;
    }
    for (int i = 0; i < k; ++i)
      for (int j = 0; j < k; ++j) x[i] = (x[i] + V[i][j] * y[j]) % q;
    u64 next = 0;
    for (int j = 0; j < k; ++j) next = (next + x[j] * a[2 * k - 1 - j]) % q;
    return next;
  }

  void run() {
    ans.reserve(cases.size());
    for (const Case &c : cases) {
      u64 rest = c.m, value = 0, mod = 1;
      for (u64 p = 2; rest > 1; ++p) {
        if (p * p > rest) p = rest;
        if (rest % p) continue;
        u64 q = 1;
        while (rest % p == 0) rest /= p, q *= p;
        const u64 t = next_term(c.a, p, q);
        const u64 h = (t + q - value % q) % q * inverse(mod % q, q) % q;
        value += mod * h, mod *= q;
      }
      ans.push_back(value);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
