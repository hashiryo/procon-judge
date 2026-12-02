// Library Checker の tree/point_set_tree_path_composite_sum
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc) の sol/naive.cpp の写し。
// 各クエリのあとに木を作り直し、根から DFS して Σ P(r, v) を求める O(NQ)。
// 元のソースにあった N*Q > 1e8 の早期終了は、大きいケースで TLE させるために消した。
// 変えた所は入出力を pj.hpp の must_scan と print_all にしたことと、その早期終了を消したことだけ。
#include "pj.hpp"

template <uint32_t mod>
struct LazyMontgomeryModInt {
  using mint = LazyMontgomeryModInt;
  using i32 = int32_t;
  using u32 = uint32_t;
  using u64 = uint64_t;

  static constexpr u32 get_r() {
    u32 ret = mod;
    for (i32 i = 0; i < 4; ++i) ret *= 2 - mod * ret;
    return ret;
  }

  static constexpr u32 r = get_r();
  static constexpr u32 n2 = -u64(mod) % mod;
  static_assert(mod < (1 << 30), "invalid, mod >= 2 ^ 30");
  static_assert((mod & 1) == 1, "invalid, mod % 2 == 0");
  static_assert(r * mod == 1, "this code has bugs.");

  u32 a;

  constexpr LazyMontgomeryModInt() : a(0) {}
  constexpr LazyMontgomeryModInt(const int64_t& b)
      : a(reduce(u64(b % mod + mod) * n2)){};

  static constexpr u32 reduce(const u64& b) {
    return (b + u64(u32(b) * u32(-r)) * mod) >> 32;
  }

  constexpr mint& operator+=(const mint& b) {
    if (i32(a += b.a - 2 * mod) < 0) a += 2 * mod;
    return *this;
  }

  constexpr mint& operator-=(const mint& b) {
    if (i32(a -= b.a) < 0) a += 2 * mod;
    return *this;
  }

  constexpr mint& operator*=(const mint& b) {
    a = reduce(u64(a) * b.a);
    return *this;
  }

  constexpr mint operator+(const mint& b) const { return mint(*this) += b; }
  constexpr mint operator-(const mint& b) const { return mint(*this) -= b; }
  constexpr mint operator*(const mint& b) const { return mint(*this) *= b; }

  constexpr u32 get() const {
    u32 ret = reduce(a);
    return ret >= mod ? ret - mod : ret;
  }
};

using mint = LazyMontgomeryModInt<998244353>;

vector<mint> naive(int N, int Q, vector<int> A, vector<int> U, vector<int> V,
                   vector<int> B, vector<int> C, vector<int> cmd, vector<int> I,
                   vector<int> X, vector<int> Y, vector<int> R) {
  vector<mint> ans(Q);

  for (int q = 0; q < Q; q++) {
    if (cmd[q] == 0) {
      A[I[q]] = X[q];
    } else {
      B[I[q]] = X[q], C[I[q]] = Y[q];
    }
    vector<vector<pair<int, pair<mint, mint>>>> g(N);
    for (int i = 0; i + 1 < N; i++) {
      g[U[i]].emplace_back(V[i], make_pair(B[i], C[i]));
      g[V[i]].emplace_back(U[i], make_pair(B[i], C[i]));
    }
    auto dfs = [&](auto rc, int c, int p) -> pair<mint, mint> {
      pair<mint, mint> res{0, 0};
      for (auto& dab : g[c]) {
        int d = dab.first;
        if (d == p) continue;
        auto [a, b] = dab.second;
        auto [x, n] = rc(rc, d, c);
        res.first += (x + A[d]) * a + b * (n + 1);
        res.second += n + 1;
      }
      return res;
    };
    ans[q] = dfs(dfs, R[q], -1).first + A[R[q]];
  }
  return ans;
}

signed main() {
  int N, Q;
  must_scan(scanf("%d %d", &N, &Q), 2);
  vector<int> A(N);
  for (auto& x : A) must_scan(scanf("%d", &x), 1);
  vector<int> U(N - 1), V(N - 1), B(N - 1), C(N - 1);
  for (int i = 0; i + 1 < N; i++) {
    must_scan(scanf("%d %d %d %d", &U[i], &V[i], &B[i], &C[i]), 4);
  }
  vector<int> cmd(Q), I(Q), X(Q), Y(Q, -1), R(Q);
  for (int i = 0; i < Q; i++) {
    must_scan(scanf("%d %d %d", &cmd[i], &I[i], &X[i]), 3);
    if (cmd[i] == 1) must_scan(scanf("%d", &Y[i]), 1);
    must_scan(scanf("%d", &R[i]), 1);
  }

  auto an = naive(N, Q, A, U, V, B, C, cmd, I, X, Y, R);
  vector<uint32_t> out(Q);
  for (int i = 0; i < Q; i++) out[i] = an[i].get();
  print_all(out);
}
