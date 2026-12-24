#include "pj.hpp"
// NeoLibrary の poly_product で多項式の列の積を出す。次数の近い多項式を 8 本ずつ並べ、変換のまま木で掛ける。
// 係数は 1 本の配列に読み、多項式ごとの部分列の並びを渡す (多項式ごとの vector を作らない)。
// a_{i,d_i} は 0 でないので、積の次数は Σ d_i になり、戻り値の長さは Σ d_i + 1 (N = 0 のときは 1 項で 1)。入出力は ScannerSimd と PrinterSimd。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;

signed main() {
  ScannerSimd in;
  PrinterSimd out;
  int n;
  in >> n;
  vector<Mint> pool;
  pool.reserve(1000000);  // 次数の和と本数はどちらも 500000 以下
  vector<int> start(n + 1);
  for (int i = 0; i < n; ++i) {
    int d;
    in >> d;
    pool.resize(start[i] + d + 1);
    in >> std::span(pool).subspan(start[i]);
    start[i + 1] = start[i] + d + 1;
  }
  vector<std::span<const Mint>> fs(n);
  for (int i = 0; i < n; ++i) fs[i] = {pool.data() + start[i], pool.data() + start[i + 1]};
  const vector<Mint> f = poly_product(std::move(fs));
  out.print(f);
  out.flush();
}
