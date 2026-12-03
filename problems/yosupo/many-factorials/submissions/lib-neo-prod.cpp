#include "pj.hpp"
// NeoLibrary の poly_product と multipoint_eval で many-factorials を解く。
// (kB)! の表 (B = 2^11) を sample_points_shift の倍々で作り、問い n = qB + r は
//   r <= B/2 のとき (qB)! × Π_{i=1}^{r} (qB + i)、(q+1)B が法を超えないので上端から掛けられる。
//   r > B/2 のとき ((q+1)B)! / Π_{i=r+1}^{B} (qB + i)。割り算は 1 問ずつ逆元を取らず、まとめて 1 回の逆元で作る。
// Π は x(x-1)...(x-2^b+1) (poly_product で作る) を r の 2 進分解の点で評価して掛ける
// (Library Checker の correct_log_time_multieval.cpp と同じ形で、問い 1 本が O(log B) 回の評価になる)。
// 評価は bit ごとに 2^b 点ずつ束ねて multipoint_eval に渡す。小さい次数 (2^b <= 32) は 1 点ずつ直接評価する。
// 今の lib-neo.cpp は問い 1 本が最大 B/2 = 1024 回の積で、問い 1 本の費用が B に比例する。
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/multipoint.hpp"
#include "neo/base/core/poly/poly_product.hpp"
#include "neo/base/core/poly/sample_shift.hpp"

using Mint = ZMod<998244353>;
constexpr int LOG_B = 11;
constexpr int B = 1 << LOG_B;
constexpr unsigned MOD = 998244353;
constexpr int BLOCK_NUM = MOD >> LOG_B;  // floor(998244353 / 2^11) = 487424

// f[k] = (k B)! を k = 0..BLOCK_NUM で作る。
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

static Mint eval_direct(const vector<Mint>& f, Mint x) {
  Mint r = 0;
  for (size_t i = f.size(); i--;) r = r * x + f[i];
  return r;
}

signed main() {
  FastScanner in;
  const int T = in.next_i32();
  vector<u32> ns(T);
  for (auto& x : ns) x = (u32)in.next_int();
  const vector<Mint> tbl = build_block_factorial();
  // x(x-1)...(x-2^b+1) を b = 0..LOG_B-1 で作る (r は B/2 以下に直してあるので、2^LOG_B は要らない)。
  vector<vector<Mint>> fb(LOG_B);
  for (int b = 0; b < LOG_B; ++b) {
    vector<vector<Mint>> fs(size_t(1) << b);
    for (int i = 0; i < (1 << b); ++i) fs[i] = {-Mint(i), Mint(1)};
    fb[b] = poly_product(std::move(fs));
  }
  // 問いを bit ごとの評価点に分ける。r が B/2 より大きい問いは上端からの補集合にして、分母の方を掛ける。
  vector<vector<pair<u32, int>>> ev(LOG_B);
  vector<Mint> base(T), den(T, Mint(1));
  vector<char> comp(T, 0);
  for (int t = 0; t < T; ++t) {
    const u32 n = ns[t];
    const u32 q = n >> LOG_B;
    u32 r = n & u32(B - 1), m;
    if (2 * r <= u32(B)) {
      base[t] = tbl[q], m = n;
    } else {
      base[t] = tbl[q + 1], comp[t] = 1, m = (q + 1) << LOG_B, r = u32(B) - r;
    }
    for (; r; r&= r - 1) {
      const int b = __builtin_ctz(r);
      ev[b].emplace_back(m, t);
      m-= 1u << b;
    }
  }
  for (int b = 0; b < LOG_B; ++b) {
    const int cnt = int(ev[b].size()), w = 1 << b;
    if (cnt == 0) continue;
    if (w <= 32) {  // 小さい次数は 1 点ずつ直接評価する
      for (int i = 0; i < cnt; ++i) {
        const int t = ev[b][i].second;
        const Mint v = eval_direct(fb[b], Mint(ev[b][i].first));
        (comp[t] ? den[t] : base[t])*= v;
      }
      continue;
    }
    for (int l = 0; l < cnt; l+= w) {
      const int r = std::min(l + w, cnt);
      vector<Mint> xs(r - l);
      for (int i = l; i < r; ++i) xs[i - l] = Mint(ev[b][i].first);
      const vector<Mint> ys = multipoint_eval(fb[b], xs);
      for (int i = l; i < r; ++i) {
        const int t = ev[b][i].second;
        (comp[t] ? den[t] : base[t])*= ys[i - l];
      }
    }
  }
  // 補集合の分母をまとめて逆元にする。
  vector<int> idx;
  for (int t = 0; t < T; ++t)
    if (comp[t]) idx.push_back(t);
  vector<Mint> pre(idx.size() + 1, Mint(1));
  for (size_t i = 0; i < idx.size(); ++i) pre[i + 1] = pre[i] * den[idx[i]];
  Mint inv = pre.back().inv();
  vector<u32> ans(T);
  for (int t = 0; t < T; ++t) ans[t] = base[t].val();
  for (size_t i = idx.size(); i--;) {
    const int t = idx[i];
    ans[t] = (base[t] * inv * pre[i]).val();
    inv*= den[t];
  }
  print_all(ans);
}
