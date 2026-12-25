#include "pj.hpp"
// NeoLibrary の FactorialLarge の表と poly_product、multipoint_eval で many-factorials を解く。
// (kB)! の表 (B = 2^11) は FactorialLarge が sample_points_shift の倍々で作る。
// 問い n = qB + r は
//   r <= B/2 のとき (qB)! × Π_{i=1}^{r} (qB + i)、(q+1)B が法を超えないので上端から掛けられる。
//   r > B/2 のとき ((q+1)B)! / Π_{i=r+1}^{B} (qB + i)。割り算は 1 問ずつ逆元を取らず、まとめて 1 回の逆元で作る。
// Π は x(x-1)...(x-2^b+1) (poly_product で作る) を r の 2 進分解の点で評価して掛ける
// (Library Checker の correct_log_time_multieval.cpp と同じ形で、問い 1 本が O(log B) 回の評価になる)。
// 評価は bit ごとに 2^b 点ずつ束ねて multipoint_eval に渡す。小さい次数 (2^b <= 32) は 1 点ずつ直接評価する。
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial_large.hpp"
#include "neo/base/core/poly/multipoint.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;
constexpr int LOG_B = 11;
constexpr int B = 1 << LOG_B;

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
  const FactorialLarge<Mint> fac(LOG_B);
  assert(fac.block_size() == u32(B));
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
      base[t] = fac.block_factorial(q), m = n;
    } else {
      base[t] = fac.block_factorial(q + 1), comp[t] = 1, m = (q + 1) << LOG_B, r = u32(B) - r;
    }
    for (; r; r &= r - 1) {
      const int b = __builtin_ctz(r);
      ev[b].emplace_back(m, t);
      m -= 1u << b;
    }
  }
  for (int b = 0; b < LOG_B; ++b) {
    const int cnt = int(ev[b].size()), w = 1 << b;
    if (cnt == 0) continue;
    if (w <= 32) {  // 小さい次数は 1 点ずつ直接評価する
      for (int i = 0; i < cnt; ++i) {
        const int t = ev[b][i].second;
        const Mint v = eval_direct(fb[b], Mint(ev[b][i].first));
        (comp[t] ? den[t] : base[t]) *= v;
      }
      continue;
    }
    for (int l = 0; l < cnt; l += w) {
      const int r = std::min(l + w, cnt);
      vector<Mint> xs(r - l);
      for (int i = l; i < r; ++i) xs[i - l] = Mint(ev[b][i].first);
      const vector<Mint> ys = multipoint_eval(fb[b], xs);
      for (int i = l; i < r; ++i) {
        const int t = ev[b][i].second;
        (comp[t] ? den[t] : base[t]) *= ys[i - l];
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
    inv *= den[t];
  }
  print_all(ans);
}
