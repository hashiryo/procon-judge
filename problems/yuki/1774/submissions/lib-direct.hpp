#pragma once
// 手書き。大三角 (u, v, w) の 2 本のベクトル e_u - e_v、e_v - e_w から、組ごとの乱数 x_i を入れた交代行列
// M = sum_i x_i (a_i b_i^T - b_i a_i^T) を作り、組を 1 つ足すたびに rank / 2 を更新する。
// B は M[B,B] が正則な添字の集合で、W = M[B,B]^{-1}。v が行空間に入るのは v_O = -C^T W v_B のとき (C = M[B,O]) で、
// rho(v) = v_O + C^T W v_B の 2 本が独立なら rank が 2 増える。W は Woodbury、B の延長はブロックの逆行列で直す。
// NeoLibrary と同じ算法を、法 998244353 の剰余を % で取る形 (Barrett を使わない) で書いたもの。
struct Solver {
  static constexpr unsigned MOD = 998244353;
  int n;
  const vector<array<int, 3>> &tri;
  // 要素ごとの非零 (位置と値)
  vector<int> off, pos;
  vector<unsigned> val;
  vector<int> ans;
  // 状態
  vector<unsigned> M;  // n x n
  vector<int> B, posb;
  vector<unsigned> W;  // |B| x |B|
  int nu = 0;

  Solver(int n, const vector<array<int, 3>> &tri) : n(n), tri(tri) {
    const int m = tri.size();
    off.resize(2 * m + 1);
    for (int i = 0; i < m; ++i) {
      const auto [u, v, w] = tri[i];
      off[2 * i] = (int)pos.size();
      pos.push_back(u), val.push_back(1);
      pos.push_back(v), val.push_back(MOD - 1);
      off[2 * i + 1] = (int)pos.size();
      pos.push_back(v), val.push_back(1);
      pos.push_back(w), val.push_back(MOD - 1);
    }
    off[2 * m] = (int)pos.size();
  }

  static unsigned modpow(unsigned a, unsigned long long e) {
    unsigned long long r = 1, b = a;
    for (; e; e >>= 1, b = b * b % MOD)
      if (e & 1) r = r * b % MOD;
    return (unsigned)r;
  }
  static bool inv2(const unsigned a[2][2], unsigned r[2][2]) {
    const unsigned long long det = ((unsigned long long)a[0][0] * a[1][1] + (unsigned long long)(MOD - a[0][1]) * a[1][0]) % MOD;
    if (det == 0) return false;
    const unsigned iv = modpow((unsigned)det, MOD - 2);
    r[0][0] = (unsigned)((unsigned long long)a[1][1] * iv % MOD);
    r[0][1] = (unsigned)((unsigned long long)(MOD - a[0][1]) * iv % MOD);
    r[1][0] = (unsigned)((unsigned long long)(MOD - a[1][0]) * iv % MOD);
    r[1][1] = (unsigned)((unsigned long long)a[0][0] * iv % MOD);
    return true;
  }

  // 組 i を足す。a, b は (位置, 値) の列。
  void add(const vector<pair<int, unsigned>> &a, const vector<pair<int, unsigned>> &b, unsigned x) {
    const int k = B.size(), O = n - k;
    vector<unsigned> t(k), s(k);
    for (auto [p, v] : a)
      if (posb[p] >= 0)
        for (int i = 0; i < k; ++i) t[i] = (unsigned)((t[i] + (unsigned long long)W[(size_t)i * k + posb[p]] * v) % MOD);
    for (auto [p, v] : b)
      if (posb[p] >= 0)
        for (int i = 0; i < k; ++i) s[i] = (unsigned)((s[i] + (unsigned long long)W[(size_t)i * k + posb[p]] * v) % MOD);
    vector<unsigned> ra(O), rb(O);
    vector<int> oidx(O);
    for (int j = 0, q = 0; j < n; ++j) {
      if (posb[j] >= 0) continue;
      oidx[q] = j;
      unsigned sa = 0, sb = 0;
      for (int i = 0; i < k; ++i) {
        sa = (unsigned)((sa + (unsigned long long)M[(size_t)B[i] * n + j] * t[i]) % MOD);
        sb = (unsigned)((sb + (unsigned long long)M[(size_t)B[i] * n + j] * s[i]) % MOD);
      }
      for (auto [p, v] : a)
        if (p == j) sa = (unsigned)((sa + v) % MOD);
      for (auto [p, v] : b)
        if (p == j) sb = (unsigned)((sb + v) % MOD);
      ra[q] = sa, rb[q] = sb, ++q;
    }
    bool indep = false;
    int first = -1;
    for (int q = 0; q < O; ++q)
      if (ra[q]) {
        first = q;
        break;
      }
    if (first >= 0) {
      const unsigned lam = (unsigned)((unsigned long long)rb[first] * modpow(ra[first], MOD - 2) % MOD);
      for (int q = 0; q < O; ++q)
        if (rb[q] != (unsigned)((unsigned long long)lam * ra[q] % MOD)) {
          indep = true;
          break;
        }
    }
    // M を更新 (a = e_u - e_v、b = e_v - e_w の 3 組)
    {
      const int u = a[0].first, v = a[1].first, w = b[1].first;
      const unsigned xm = (unsigned)(MOD - x);
      M[(size_t)u * n + v] = (unsigned)((M[(size_t)u * n + v] + x) % MOD);
      M[(size_t)v * n + u] = (unsigned)((M[(size_t)v * n + u] + xm) % MOD);
      M[(size_t)u * n + w] = (unsigned)((M[(size_t)u * n + w] + xm) % MOD);
      M[(size_t)w * n + u] = (unsigned)((M[(size_t)w * n + u] + x) % MOD);
      M[(size_t)v * n + w] = (unsigned)((M[(size_t)v * n + w] + x) % MOD);
      M[(size_t)w * n + v] = (unsigned)((M[(size_t)w * n + v] + xm) % MOD);
    }
    // W を Woodbury で更新
    if (k) {
      vector<unsigned> wa(k), wb(k);
      for (auto [p, v] : a)
        if (posb[p] >= 0)
          for (int i = 0; i < k; ++i) wa[i] = (unsigned)((wa[i] + (unsigned long long)W[(size_t)i * k + posb[p]] * v) % MOD);
      for (auto [p, v] : b)
        if (posb[p] >= 0)
          for (int i = 0; i < k; ++i) wb[i] = (unsigned)((wb[i] + (unsigned long long)W[(size_t)i * k + posb[p]] * v) % MOD);
      vector<unsigned> v0(k), v1(k);
      for (auto [p, v] : b)
        if (posb[p] >= 0) v0[posb[p]] = (unsigned)((v0[posb[p]] + v) % MOD);
      for (auto [p, v] : a)
        if (posb[p] >= 0) v1[posb[p]] = (unsigned)((v1[posb[p]] + v) % MOD);
      unsigned S[2][2] = {{1, 0}, {0, 1}};
      {
        unsigned long long x0 = 0, x1 = 0, y0 = 0, y1 = 0;
        for (int i = 0; i < k; ++i) {
          x0 = (x0 + (unsigned long long)v0[i] * wa[i]) % MOD, x1 = (x1 + (unsigned long long)v1[i] * wa[i]) % MOD;
          y0 = (y0 + (unsigned long long)v0[i] * wb[i]) % MOD, y1 = (y1 + (unsigned long long)v1[i] * wb[i]) % MOD;
        }
        S[0][0] = (unsigned)((S[0][0] + (unsigned long long)x * x0) % MOD);
        S[0][1] = (unsigned)((S[0][1] + (unsigned long long)(MOD - x) * y0) % MOD);
        S[1][0] = (unsigned)((S[1][0] + (unsigned long long)x * x1) % MOD);
        S[1][1] = (unsigned)((S[1][1] + (unsigned long long)(MOD - x) * y1) % MOD);
      }
      unsigned Si[2][2];
      if (!inv2(S, Si)) return;  // 実際には起きない (assert の代わりに諦める)
      vector<unsigned> r0(k), r1(k);
      for (auto [p, v] : b)
        if (posb[p] >= 0)
          for (int i = 0; i < k; ++i) r0[i] = (unsigned)((r0[i] + (unsigned long long)v * W[(size_t)posb[p] * k + i]) % MOD);
      for (auto [p, v] : a)
        if (posb[p] >= 0)
          for (int i = 0; i < k; ++i) r1[i] = (unsigned)((r1[i] + (unsigned long long)v * W[(size_t)posb[p] * k + i]) % MOD);
      vector<unsigned> t0(k), t1(k);
      for (int i = 0; i < k; ++i) {
        t0[i] = (unsigned)(((unsigned long long)Si[0][0] * r0[i] + (unsigned long long)Si[0][1] * r1[i]) % MOD);
        t1[i] = (unsigned)(((unsigned long long)Si[1][0] * r0[i] + (unsigned long long)Si[1][1] * r1[i]) % MOD);
      }
      for (int i = 0; i < k; ++i) {
        const unsigned c0 = (unsigned)((unsigned long long)x * wa[i] % MOD);
        const unsigned c1 = (unsigned)((unsigned long long)(MOD - x) * wb[i] % MOD);
        for (int j = 0; j < k; ++j)
          W[(size_t)i * k + j] = (unsigned)((W[(size_t)i * k + j] + (unsigned long long)(MOD - c0) * t0[j] + (unsigned long long)(MOD - c1) * t1[j]) % MOD);
      }
    }
    if (!indep) return;
    // G' の非零の 2 つの添字を探す
    int pi = -1, pj = -1;
    {
      vector<int> cand;
      for (int q = 0; q < O; ++q)
        if (ra[q] || rb[q]) cand.push_back(oidx[q]);
      for (int ii : cand) {
        vector<unsigned> u(k), z(k);
        for (int p = 0; p < k; ++p) u[p] = M[(size_t)ii * n + B[p]];
        for (int p = 0; p < k; ++p)
          if (u[p])
            for (int q = 0; q < k; ++q) z[q] = (unsigned)((z[q] + (unsigned long long)u[p] * W[(size_t)p * k + q]) % MOD);
        for (int jj : cand) {
          if (jj == ii) continue;
          unsigned g = M[(size_t)ii * n + jj];
          for (int q = 0; q < k; ++q)
            if (M[(size_t)B[q] * n + jj]) g = (unsigned)((g + (unsigned long long)(MOD - z[q]) * M[(size_t)B[q] * n + jj]) % MOD);
          if (g) {
            pi = ii, pj = jj;
            break;
          }
        }
        if (pi >= 0) break;
      }
      if (pi < 0) return;
    }
    // B を延ばして W を作り直す
    {
      const int k2 = k + 2;
      vector<int> B2 = B;
      B2.push_back(pi), B2.push_back(pj);
      vector<unsigned> a12((size_t)k * 2);
      for (int p = 0; p < k; ++p) a12[(size_t)p * 2] = M[(size_t)B[p] * n + pi], a12[(size_t)p * 2 + 1] = M[(size_t)B[p] * n + pj];
      vector<unsigned> WA((size_t)k * 2), AW2((size_t)2 * k);
      for (int p = 0; p < k; ++p)
        for (int c = 0; c < 2; ++c) {
          unsigned long long sum = 0;
          for (int q = 0; q < k; ++q) sum = (sum + (unsigned long long)W[(size_t)p * k + q] * a12[(size_t)q * 2 + c]) % MOD;
          WA[(size_t)p * 2 + c] = (unsigned)sum;
        }
      for (int c = 0; c < 2; ++c)
        for (int q = 0; q < k; ++q) {
          unsigned long long sum = 0;
          for (int p = 0; p < k; ++p) sum = (sum + (unsigned long long)(MOD - a12[(size_t)p * 2 + c]) * W[(size_t)p * k + q]) % MOD;
          AW2[(size_t)c * k + q] = (unsigned)sum;
        }
      unsigned S2[2][2];
      for (int r = 0; r < 2; ++r)
        for (int c = 0; c < 2; ++c) {
          unsigned long long sum = 0;
          for (int q = 0; q < k; ++q) sum = (sum + (unsigned long long)AW2[(size_t)r * k + q] * a12[(size_t)q * 2 + c]) % MOD;
          S2[r][c] = (unsigned)((M[(size_t)(r ? pj : pi) * n + (c ? pj : pi)] + MOD - sum) % MOD);
        }
      unsigned Si2[2][2];
      if (!inv2(S2, Si2)) return;
      vector<unsigned> Wn((size_t)k2 * k2);
      for (int p = 0; p < k; ++p)
        for (int q = 0; q < k; ++q) {
          unsigned long long sum = W[(size_t)p * k + q];
          for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 2; ++c) sum = (sum + (unsigned long long)WA[(size_t)p * 2 + r] * Si2[r][c] % MOD * AW2[(size_t)c * k + q]) % MOD;
          Wn[(size_t)p * k2 + q] = (unsigned)sum;
        }
      for (int p = 0; p < k; ++p)
        for (int c = 0; c < 2; ++c) {
          unsigned long long sum = 0;
          for (int r = 0; r < 2; ++r) sum = (sum + (unsigned long long)WA[(size_t)p * 2 + r] * Si2[r][c]) % MOD;
          Wn[(size_t)p * k2 + (k + c)] = (unsigned)((MOD - sum) % MOD);
        }
      for (int r = 0; r < 2; ++r)
        for (int q = 0; q < k; ++q) {
          unsigned long long sum = 0;
          for (int c = 0; c < 2; ++c) sum = (sum + (unsigned long long)Si2[r][c] * AW2[(size_t)c * k + q]) % MOD;
          Wn[(size_t)(k + r) * k2 + q] = (unsigned)((MOD - sum) % MOD);
        }
      for (int r = 0; r < 2; ++r)
        for (int c = 0; c < 2; ++c) Wn[(size_t)(k + r) * k2 + (k + c)] = Si2[r][c];
      B.swap(B2);
      for (int p = 0; p < k2; ++p) posb[B[p]] = p;
      W.swap(Wn);
      ++nu;
    }
  }

  void run() {
    M.assign((size_t)n * n, 0);
    posb.assign(n, -1);
    B.clear(), W.clear(), nu = 0;
    unsigned long long seed = 0x243f6a8885a308d3ull;
    auto rnd = [&] {
      unsigned long long z = (seed += 0x9e3779b97f4a7c15ull);
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
      return z ^ (z >> 31);
    };
    const int m = (int)off.size() / 2;
    vector<pair<int, unsigned>> a, b;
    ans.reserve(m);
    for (int i = 0; i < m; ++i) {
      a.clear(), b.clear();
      for (int j = off[2 * i]; j < off[2 * i + 1]; ++j) a.push_back({pos[j], val[j]});
      for (int j = off[2 * i + 1]; j < off[2 * i + 2]; ++j) b.push_back({pos[j], val[j]});
      unsigned x;
      do x = (unsigned)(rnd() % MOD);
      while (x == 0);
      add(a, b, x);
      ans.push_back(nu);
    }
  }

  const vector<int> &answer() const { return ans; }
};
