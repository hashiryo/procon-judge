#pragma once
// 手書き。大三角 (u, v, w) の 2 本のベクトル e_u - e_v、e_v - e_w から、組ごとの乱数 x_i を入れた交代行列 M = sum_i x_i (a_i b_i^T - b_i a_i^T) を疎に作り、掃き出して rank / 2 を返す。NeoLibrary と同じ算法を、法 998244353 の剰余を % で取る形 (Barrett を使わない) で書いたもの。乱数は固定の種の splitmix64。
struct Solver {
  static constexpr unsigned MOD = 998244353;
  int n;
  const vector<array<int, 3>> &tri;
  int ans = 0;

  Solver(int n, const vector<array<int, 3>> &tri) : n(n), tri(tri) {}

  static unsigned modpow(unsigned a, unsigned long long e) {
    unsigned long long r = 1, b = a;
    for (; e; e >>= 1, b = b * b % MOD)
      if (e & 1) r = r * b % MOD;
    return (unsigned)r;
  }

  void run() {
    const int m = tri.size();
    vector<unsigned> mat((size_t)n * n);
    unsigned long long seed = 0x243f6a8885a308d3ull;
    auto rnd = [&] {
      unsigned long long z = (seed += 0x9e3779b97f4a7c15ull);
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
      return z ^ (z >> 31);
    };
    // 組 i の 2 本のベクトル a = e_u - e_v、b = e_v - e_w。a と b を 2 本ずつ (位置, 符号) で持つ。
    for (int i = 0; i < m; ++i) {
      const auto [u, v, w] = tri[i];
      unsigned x;
      do x = (unsigned)(rnd() % MOD);
      while (x == 0);
      unsigned* row_u = mat.data() + (size_t)u * n;
      unsigned* row_v = mat.data() + (size_t)v * n;
      unsigned* row_w = mat.data() + (size_t)w * n;
      // x (a b^T - b a^T) の非零は (u, v)、(v, w)、(u, w) の 3 組 (対角は打ち消える)。
      row_u[v] = (row_u[v] + x) % MOD;
      row_v[u] = (row_v[u] + MOD - x) % MOD;
      row_u[w] = (row_u[w] + MOD - x) % MOD;
      row_w[u] = (row_w[u] + x) % MOD;
      row_v[w] = (row_v[w] + x) % MOD;
      row_w[v] = (row_w[v] + MOD - x) % MOD;
    }
    int rk = 0;
    for (int c = 0; c < n; ++c) {
      int p = rk;
      while (p < n && mat[(size_t)p * n + c] == 0) ++p;
      if (p == n) continue;
      if (p != rk)
        for (int j = c; j < n; ++j) swap(mat[(size_t)p * n + j], mat[(size_t)rk * n + j]);
      unsigned* base = &mat[(size_t)rk * n];
      const unsigned iv = modpow(base[c], MOD - 2);
      for (int j = c; j < n; ++j) base[j] = (unsigned)((unsigned long long)base[j] * iv % MOD);
      for (int i = rk + 1; i < n; ++i) {
        unsigned* row = &mat[(size_t)i * n];
        const unsigned f = row[c];
        if (!f) continue;
        for (int j = c; j < n; ++j)
          row[j] = (unsigned)((row[j] + (unsigned long long)(MOD - f) * base[j]) % MOD);
      }
      ++rk;
    }
    ans = rk / 2;
  }

  int answer() const { return ans; }
};
