// NeoLibrary の poly_product で Π_{i=1}^{K} (1 - i x) を作り、その逆元で第 2 種スターリング数を出す。
// Σ_{n>=0} S(n+K, K) x^n = 1 / Π_{i=1}^{K} (1 - i x) なので、n = K..N の答えは逆元の 0..N-K 次の係数。
// lib-neo.cpp は (e^x - 1)^K を fps::pow (log と exp の 2 回の Newton) で作る。こちらは積の木と逆元 1 回で済む。
// 逆元の 0..N-K 次しか要らないので、積は先頭 N-K+1 項までに切り詰めて作る (poly_product の n)。
// K = 0 のときは積が 1 になり、逆元は 1 のあとが 0 の列になる。
// 入出力は NeoLibrary の Scanner と Printer (neo/base/core/io/) で行う (lib-neo.cpp、lib-neo-switch.cpp と同じ)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;

signed main() {
  Scanner in;
  Printer out;
  int n, k;
  in >> n >> k;
  const int len = n - k + 1;
  std::vector<std::vector<Mint>> fs(k);
  for (int i = 0; i < k; ++i) fs[i] = {Mint(1), -Mint(i + 1)};
  std::vector<Mint> p = poly_product(std::move(fs), len);
  // poly_product は先頭 len 項に 0 を詰めて返す。fps::inv は f が n 項より短くてもよいので、
  // 積の次数より後ろの 0 を落として渡す (K が小さいと、詰めた分だけ変換の長さが伸びる)。
  while (!p.empty() && p.back() == Mint(0)) p.pop_back();
  const std::vector<Mint> q = fps::inv(p, len);
  for (int i = 0; i < len; ++i) out << q[i].val() << (i + 1 < len ? ' ' : '\n');
}
