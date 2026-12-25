// NeoLibrary の krawtchouk_transform (neo/base/core/poly/krawtchouk_transform.hpp) を使う。
// 遷移行列の固有関数が Krawtchouk 多項式なので、Krawtchouk 変換したあとに固有値 (1 - 2j/N)^K を掛けて戻す。
// 入出力は NeoLibrary の Scanner と Printer。
#include <cstdint>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/poly/krawtchouk_transform.hpp"
int main() {
  using Z = ZMod<998244353>;
  Scanner in;
  Printer out;
  int n;
  std::uint64_t k;
  in >> n >> k;
  const Z inv_total = Z(1000000000 % 998244353).inv();
  std::vector<Z> p(n + 1);
  for (Z &x : p) {
    std::uint32_t a;
    in >> a;
    x = Z(a) * inv_total;
  }
  std::vector<Z> spectral = krawtchouk_transform(p);
  const Z inv_n = Z(n).inv();
  for (int j = 0; j <= n; ++j) {
    const Z eigen = Z(1) - Z(2u * j) * inv_n;
    spectral[j] *= eigen.pow(k);
  }
  const std::vector<Z> answer = inverse_krawtchouk_transform(spectral);
  for (int i = 0; i <= n; ++i) {
    if (i) out << ' ';
    out << answer[i];
  }
  out << '\n';
}
