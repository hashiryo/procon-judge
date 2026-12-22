#include "pj.hpp"
// NeoLibrary の primitive_root と convolve で、乗法モノイド Z/PZ の畳み込みを出す。
// P は素数なので、0 でない剰余は原始根 g の冪で 1 周する。log_g で添字を Z/(P-1)Z に写すと、
// 0 でない所の積は長さ P-1 の巡回畳み込みになる。線形の畳み込み 1 回を折り返して巡回にする。
// 0 が絡む組 (i = 0 か j = 0) は先に足しておく。添字の表は g の冪を 1 周して作る O(P)。
// Library Checker のテストデータは P <= 524288 (素数)。写し (yosupo_409660.cpp) も
// 同じく原始根で写して NTT を回す形。入出力は Scanner と Printer。
#include "neo/algo/compute/nt/primitive_root.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

using Mint = ZMod<998244353>;

signed main() {
  Scanner in;
  Printer out;
  int P;
  in >> P;
  vector<u32> a(P), b(P);
  for (auto& x : a) in >> x;
  for (auto& x : b) in >> x;
  const int L = P - 1;
  // val[k] = g^k (0 <= k < P-1)。log_g の逆引きの表になる。
  const unsigned long long g = primitive_root((unsigned long long)P);
  vector<int> val(L);
  {
    unsigned long long x = 1;
    for (int k = 0; k < L; ++k) val[k] = (int)x, x = x * g % (unsigned long long)P;
  }
  vector<Mint> A(L), B(L);
  for (int k = 0; k < L; ++k) A[k] = Mint(a[val[k]]), B[k] = Mint(b[val[k]]);
  // 0 が絡む組。i j = 0 (mod P) は i = 0 か j = 0。
  Mint sum_a = 0, sum_b = 0;
  for (int i = 0; i < P; ++i) sum_a += Mint(a[i]), sum_b += Mint(b[i]);
  const Mint c0 = Mint(a[0]) * sum_b + Mint(b[0]) * sum_a - Mint(a[0]) * Mint(b[0]);
  // 長さ L の巡回畳み込み (線形の畳み込みを折り返す)。
  const vector<Mint> lin = convolve(A, B);  // 長さ 2L-1
  vector<u32> ans(P);
  ans[0] = c0.val();
  for (int m = 0; m < L; ++m) {
    Mint v = lin[m];
    if (m + L < 2 * L - 1) v += lin[m + L];
    ans[val[m]] = v.val();
  }
  for (int i = 0; i < P; ++i) out << ans[i] << (i + 1 == P ? '\n' : ' ');
  out.flush();
}
