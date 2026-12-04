// 撹乱順列の数を、NeoLibrary の ZMod (法を実行時に決める ZMod<0>) で作る。
// a_1 = 0、a_k = k * a_{k-1} + (-1)^k を 1 度の走査で書く。M は素数とは限らないが、割り算は使わない。
// 制約は 1 <= M <= 10^9 で、ZMod の法の上限 2^30 より小さい。入出力は Scanner と Printer。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

signed main() {
  Scanner in;
  Printer out;
  int n;
  unsigned m;
  in >> n >> m;
  using Mint = ZMod<0>;
  Mint::set_mod(m);
  Mint a = 0;  // a_1
  for (int k = 2; k <= n + 1; ++k) {
    if (k > 2) out << ' ';
    out << a;
    a *= Mint(k);
    if (k & 1) a -= Mint(1);
    else a += Mint(1);
  }
  out << '\n';
  out.flush();
}
