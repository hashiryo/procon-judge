#include "pj.hpp"
// NeoLibrary の sample_points_shift (標本点のずらし) で階乗の表を作る。
// (jB + 1)(jB + 2)...(jB + B) を j の多項式とみて、j = 0..B-1 の値を倍々に延ばし、
// 最後に j = B..BLOCK_NUM-1 までを 1 回のずらしで広げ、前置積を取ると (kB)! が並ぶ。
// 問いは (kB)! と残り r 個か B-r 個の積で作る (r が B/2 より大きいときは (k+1)B から割る)。
// 問いが T <= 100000 本あるので、B は 2^11 (表 487425 項、問い 1 本あたり B/2 = 1024 回まで) にした。
// 最速の 385399 は 2496 ごとに控えた 200000 項の表を埋め込んでいて、表の大きさと問いの費用の釣り合いが違う。
// Library Checker の log_time_multieval の解は、x(x-1)...(x-2^b+1) を問いの点で多点評価して
// 問い 1 本を log 時間にする。NeoLibrary の poly_product と multipoint_eval で書いた形は
// lib-neo-prod.cpp と lib-neo-faclarge-prod.cpp にあり、こちらは問い 1 本が O(B) の素直な形である。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/sample_shift.hpp"

using Mint = ZMod<998244353>;
constexpr int LOG_B = 11;
constexpr int B = 1 << LOG_B;
constexpr unsigned MOD = 998244353;
constexpr int BLOCK_NUM = MOD >> LOG_B;  // floor(998244353 / 2^11) = 487424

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
  if (BLOCK_NUM > B) {  // 表が B 項より長いので、残りは標本点のずらし 1 回で作る
    const vector<Mint> g = sample_points_shift(f, Mint(B), BLOCK_NUM - B);
    f.insert(f.end(), g.begin(), g.end());
  } else {
    f.resize(BLOCK_NUM);
  }
  for (int i = 0; i < BLOCK_NUM; ++i) f[i] *= Mint((long long)(i + 1) * B);
  // f[i] = (i B + 1)...(i B + B) になったので、前置積で f[k] = (k B)!。
  f.insert(f.begin(), Mint(1));
  for (int i = 1; i <= BLOCK_NUM; ++i) f[i] *= f[i - 1];
  return f;
}

signed main() {
  FastScanner in;
  const int T = in.next_i32();
  vector<u32> ns(T);
  for (auto& x : ns) x = (u32)in.next_int();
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
