// NeoLibrary の range_mex (neo/base/ds/range/range_mex.hpp、sirkit の写し) で、長さ M の窓の mex をまとめて求めて最小を取る。
// 入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <algorithm>
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/range_mex.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t n, w;
  in >> n >> w;
  std::vector<std::int64_t> a(n);
  in >> a;
  std::vector<RangeMexQuery> qs(n - w + 1);
  for (std::size_t i = 0; i < qs.size(); ++i) qs[i] = {i, i + w};
  const auto mex = range_mex(a, qs);
  out << *std::min_element(mex.begin(), mex.end()) << '\n';
}
