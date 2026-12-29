#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// (r_i, ..., r_{i-K+1}) を 1 段進める K×K の行列は、反転の有無が K+1 番ごとに同じになるので、K+1 段分の積はどこから取っても同じになる。
// その積を繰り返し二乗して、(N - n0) / (K+1) 回進める。
#include <algorithm>

struct Solver {
  const vector<string> &s;
  const long long n;
  const string &t;
  string ans;
  Solver(const vector<string> &s, long long n, const string &t) : s(s), n(n), t(t) {}

  void run() {
    const int k = s.size();
    const u64 L = t.size();
    vector<u64> r;
    vector<int> f;
    for (const string &w : s) {
      u64 x = 0;
      int y = 0;
      for (const char c : w) {
        const u64 d = c == 'a' ? 1 % L : L - 1;
        x = (x + (y ? L - d : d)) % L;
        y ^= c == 'b';
      }
      r.push_back(x), f.push_back(y);
    }
    const long long n0 = n <= k ? n : k + (n - k) % (k + 1);
    while ((long long)r.size() < min(n, n0 + k + 1)) {
      const int i = r.size();
      u64 x = 0;
      int y = 0;
      for (int j = 1; j <= k; ++j) x = (x + (y ? L - r[i - j] : r[i - j])) % L, y ^= f[i - j];
      r.push_back(x), f.push_back(y);
    }
    u64 rn;
    int fn;
    if (n <= (long long)r.size()) {
      rn = r[n - 1], fn = f[n - 1];
    } else {
      // P は n0+1 番目から K+1 段の積。1 段は、新しい 1 行目を P の行の符号つきの和にして、残りの行を 1 つ下げる。
      vector<u64> P(k * k, 0), top(k);
      for (int i = 0; i < k; ++i) P[i * k + i] = 1 % L;
      for (long long i = n0 + 1; i <= n0 + k + 1; ++i) {
        fill(top.begin(), top.end(), 0);
        int y = 0;
        for (int j = 1; j <= k; ++j) {
          for (int c = 0; c < k; ++c) top[c] += y ? L - P[(j - 1) * k + c] : P[(j - 1) * k + c];
          y ^= f[i - j - 1];
        }
        for (int row = k - 1; row > 0; --row) copy(P.begin() + (row - 1) * k, P.begin() + row * k, P.begin() + row * k);
        for (int c = 0; c < k; ++c) P[c] = top[c] % L;
      }
      vector<u64> v(k), w(k), Q(k * k);
      for (int j = 0; j < k; ++j) v[j] = r[n0 - 1 - j];
      for (long long m = (n - n0) / (k + 1); m;) {
        if (m & 1) {
          for (int i = 0; i < k; ++i) {
            u64 sum = 0;
            for (int j = 0; j < k; ++j) sum += P[i * k + j] * v[j];
            w[i] = sum % L;
          }
          v = w;
        }
        m >>= 1;
        if (!m) break;
        for (int i = 0; i < k; ++i)
          for (int c = 0; c < k; ++c) {
            u64 sum = 0;
            for (int j = 0; j < k; ++j) sum += P[i * k + j] * P[j * k + c];
            Q[i * k + c] = sum % L;
          }
        P = Q;
      }
      rn = v[0], fn = f[n0 - 1];
    }
    ans.resize(L);
    for (u64 i = 0; i < L; ++i) ans[i] = t[(rn + (fn ? L - i : i)) % L];
  }

  const string &answer() const { return ans; }
};
