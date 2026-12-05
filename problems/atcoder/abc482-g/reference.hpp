#pragma once
// 参照実装 (submissions/lib-direct.hpp を固定したもの)。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 頂点 i の区画にヴァンデルモンドのベクトルを置いて、辺の両端を組にし、交代行列 M = sum_i x_i (a_i b_i^T - b_i a_i^T) を疎に作る。
// 交代行列を掃き出して rank / 2 を返す。法 998244353 の剰余は % で取る (Barrett を使わない)。乱数は固定の種の splitmix64。
// 答えの確認は、辺の部分集合を全部試す brute.hpp と小さい入力で突き合わせる (pj testdata crosscheck)。
struct Solver {
  static constexpr unsigned MOD = 998244353;
  const vector<Case> &cases;
  vector<int> r, ans;
  vector<vector<int>> offset, pos;
  vector<vector<unsigned>> val;

  Solver(const vector<Case> &cases) : cases(cases) {
    const int t = cases.size();
    r.resize(t), offset.resize(t), pos.resize(t), val.resize(t);
    for (int ti = 0; ti < t; ++ti) {
      const Case &c = cases[ti];
      const int m = c.e.size();
      vector<int> st(c.n + 1, 0);
      for (int v = 0; v < c.n; ++v) st[v + 1] = st[v] + c.a[v];
      r[ti] = st[c.n];
      offset[ti].resize(2 * m + 1);
      vector<int> cnt(c.n, 0);
      for (int i = 0; i < m; ++i) {
        const auto [u, v] = c.e[i];
        const int ku = cnt[u]++, kv = cnt[v]++;
        offset[ti][2 * i] = (int)pos[ti].size();
        unsigned long long pw = 1;
        for (int j = 0; j < c.a[u]; ++j, pw = pw * ku % MOD) pos[ti].push_back(st[u] + j), val[ti].push_back((unsigned)pw);
        offset[ti][2 * i + 1] = (int)pos[ti].size();
        pw = 1;
        for (int j = 0; j < c.a[v]; ++j, pw = pw * kv % MOD) pos[ti].push_back(st[v] + j), val[ti].push_back((unsigned)pw);
      }
      offset[ti][2 * m] = (int)pos[ti].size();
    }
  }

  static unsigned modpow(unsigned a, unsigned long long e) {
    unsigned long long r = 1, b = a;
    for (; e; e >>= 1, b = b * b % MOD)
      if (e & 1) r = r * b % MOD;
    return (unsigned)r;
  }

  void run() {
    ans.resize(cases.size());
    unsigned long long seed = 0x243f6a8885a308d3ull;
    auto rnd = [&] {
      unsigned long long z = (seed += 0x9e3779b97f4a7c15ull);
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
      return z ^ (z >> 31);
    };
    vector<unsigned> mat;
    for (size_t ti = 0; ti < cases.size(); ++ti) {
      const int r = this->r[ti], m = (int)offset[ti].size() / 2;
      mat.assign((size_t)r * r, 0);
      for (int i = 0; i < m; ++i) {
        unsigned x;
        do x = (unsigned)(rnd() % MOD);
        while (x == 0);
        const int ab = offset[ti][2 * i], ae = offset[ti][2 * i + 1];
        const int bb = offset[ti][2 * i + 1], be = offset[ti][2 * i + 2];
        for (int p = ab; p < ae; ++p) {
          const unsigned av = val[ti][p];
          for (int q = bb; q < be; ++q) {
            const unsigned bv = val[ti][q];
            const unsigned t = (unsigned)((unsigned long long)x * av % MOD * bv % MOD);
            const int up = pos[ti][p], vp = pos[ti][q];
            unsigned* pu = mat.data() + (size_t)up * r + vp;
            unsigned* pv = mat.data() + (size_t)vp * r + up;
            *pu = (*pu + t) % MOD;
            *pv = (*pv + MOD - t) % MOD;
          }
        }
      }
      int rk = 0;
      for (int c = 0; c < r; ++c) {
        int p = rk;
        while (p < r && mat[(size_t)p * r + c] == 0) ++p;
        if (p == r) continue;
        if (p != rk)
          for (int j = c; j < r; ++j) swap(mat[(size_t)p * r + j], mat[(size_t)rk * r + j]);
        unsigned* base = &mat[(size_t)rk * r];
        const unsigned iv = modpow(base[c], MOD - 2);
        for (int j = c; j < r; ++j) base[j] = (unsigned)((unsigned long long)base[j] * iv % MOD);
        for (int i = rk + 1; i < r; ++i) {
          unsigned* row = &mat[(size_t)i * r];
          const unsigned f = row[c];
          if (!f) continue;
          for (int j = c; j < r; ++j) row[j] = (unsigned)((row[j] + (unsigned long long)(MOD - f) * base[j]) % MOD);
        }
        ++rk;
      }
      ans[ti] = rk / 2;
    }
  }

  const vector<int> &answer() const { return ans; }
};
