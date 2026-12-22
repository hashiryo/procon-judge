#include "pj.hpp"
// NeoLibrary の poly_product で多項式の列の積を出す。次数の近い多項式を 8 本ずつ並べ、変換のまま木で掛ける。
// 入力の N 本をそのまま渡し、積の係数を並べる。a_{i,d_i} は 0 でないので、積の次数は Σ d_i になり、
// 戻り値の長さは Σ d_i + 1 (N = 0 のときは 1 項で 1)。入出力は Scanner と Printer。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;

signed main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  vector<vector<Mint>> fs(n);
  for (auto& f : fs) {
    int d;
    in >> d;
    f.resize(d + 1);
    for (auto& x : f) {
      u32 v;
      in >> v;
      x = Mint::raw(v);
    }
  }
  const vector<Mint> f = poly_product(std::move(fs));
  for (size_t i = 0; i < f.size(); ++i) out << f[i].val() << (i + 1 == f.size() ? '\n' : ' ');
  out.flush();
}
