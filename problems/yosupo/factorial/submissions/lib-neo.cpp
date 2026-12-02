#include "pj.hpp"
// NeoLibrary の sample_points_shift (標本点のずらし) で階乗の表を作る。
// (jB + 1)(jB + 2)...(jB + B) を j の多項式とみて、j = 0..B-1 の値を倍々に延ばし、
// 最後に j = 0..BLOCK_NUM-1 まで広げて前置積を取ると (kB)! が並ぶ。問いは (kB)!
// と残り r 個か B-r 個の積で作る (r が B/2 より大きいときは (k+1)B から割る)。
// B = 2^15、表は 30465 項。問いは T <= 5 問なので、残りは 1 問ごとに B/2 回まで掛ける。
// Library Checker のテストデータは N < 998244353、T <= 5。
// 写し (yosupo_349476.cpp) は 31600 ごとのブロックの積をソースに埋め込んだ表で、方式が違う。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/sample_shift.hpp"

using Mint = ZMod<998244353>;
constexpr int LOG_B = 15;
constexpr int B = 1 << LOG_B;
constexpr unsigned MOD = 998244353;
constexpr int BLOCK_NUM = MOD >> LOG_B;  // floor(998244353 / 2^15) = 30464

// f[k] = (k B)! を、k = 0..BLOCK_NUM で作る。
static vector<Mint> build_block_factorial() {
  // f[j] = Π_{k=1}^{2^i - 1} (j 2^i + k) (j = 0..2^i-1、次数 2^i - 1 の多項式の値)。
  vector<Mint> f{1};
  for (int i = 0; i < LOG_B; ++i) {
    const int step = 1 << i;
    const vector<Mint> g = sample_points_shift(f, Mint(step), 3 * step);
    vector<Mint> nf(2 * step);
    for (int j = 0; j < 2 * step; ++j) {
      const Mint a = 2 * j < step ? f[2 * j] : g[2 * j - step];
      const Mint b = 2 * j + 1 < step ? f[2 * j + 1] : g[2 * j + 1 - step];
      nf[j] = a * b * Mint((long long)(2 * j + 1) * step);
    }
    f.swap(nf);
  }
  f.resize(BLOCK_NUM);  // BLOCK_NUM = 30464 < B なので先頭を切るだけ
  for (int i = 0; i < BLOCK_NUM; ++i) f[i] *= Mint((long long)(i + 1) * B);
  // f[i] = (i B + 1)...(i B + B) になったので、前置積で f[k] = (k B)!。
  f.insert(f.begin(), Mint(1));
  for (int i = 1; i <= BLOCK_NUM; ++i) f[i] *= f[i - 1];
  return f;
}

signed main() {
  int T;
  must_scan(scanf("%d", &T), 1);
  vector<u32> ns(T);
  for (auto& x : ns) must_scan(scanf("%u", &x), 1);
  const vector<Mint> tbl = build_block_factorial();
  vector<u32> ans(T);
  for (int t = 0; t < T; ++t) {
    const unsigned n = ns[t];
    const int q = int(n / B), r = int(n % B);
    Mint res;
    if (2 * r <= B) {
      res = tbl[q];
      for (int i = 0; i < r; ++i) res *= Mint(n - i);
    } else if (q != BLOCK_NUM) {
      res = tbl[q + 1];
      Mint den = 1;
      for (int i = 1; i <= B - r; ++i) den *= Mint(n + i);
      res *= den.inv();
    } else {
      // (MOD-1)! = -1 (Wilson)。n より後ろの積で割る。
      res = Mint(MOD - 1);
      Mint den = 1;
      for (unsigned i = MOD - 1; i > n; --i) den *= Mint(i);
      res *= den.inv();
    }
    ans[t] = res.val();
  }
  print_all(ans);
}
