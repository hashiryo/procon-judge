#include "pj.hpp"
// NeoLibrary の mul_modp_convolution (neo/algo/compute/nt/mul_modp_convolution.hpp) で、乗法モノイド Z/PZ の畳み込みを出す。
// P は素数なので、0 でない剰余を原始根の冪に写すと長さ P-1 の巡回の畳み込みになる。
// Library Checker のテストデータは P <= 524288 (素数)。写し (yosupo_409660.cpp) も同じく原始根で写して NTT を回す。
// 入出力は ScannerSimd と PrinterSimd。
#include "neo/algo/compute/nt/mul_modp_convolution.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"

using Mint = ZMod<998244353>;

signed main() {
  ScannerSimd in;
  PrinterSimd out;
  int P;
  in >> P;
  vector<Mint> a(P), b(P);
  in >> a >> b;
  out.print(mul_modp_convolution(P, a, b));
  out.flush();
}
