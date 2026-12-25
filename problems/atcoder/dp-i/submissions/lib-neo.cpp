// NeoLibrary の poly_product (neo/base/core/poly/poly_product.hpp) を素朴な積の核 Naive で使う。
// 各コインの (裏の確率) + (表の確率) x を全部掛けて、表の個数ごとの確率 (Poisson 二項分布) を作る。
// 表が N/2 + 1 個以上の項を足す。入出力は NeoLibrary の Scanner と Printer。
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/convolve/naive.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/poly/poly_product.hpp"
int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<std::vector<double>> factors;
  factors.reserve(n);
  for (int i = 0; i < n; ++i) {
    double p;
    in >> p;
    factors.push_back({1.0 - p, p});
  }
  const std::vector<double> dist = poly_product<Naive>(std::move(factors));
  double answer = 0;
  for (int k = n / 2 + 1; k < int(dist.size()); ++k) answer += dist[k];
  out.fixed(12) << answer << '\n';
}
