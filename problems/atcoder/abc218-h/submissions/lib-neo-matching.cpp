// NeoLibrary の path_matching (neo/algo/optimize/matching/path_matching.hpp) で、隣り合わない位置を k 個選ぶ和の最大を本数ごとに
// まとめて求め、k = min(R, N - R) の値を読む。位置 i の得点は、隣のランプとの間の A を両側に足したもの。入出力は NeoLibrary の
// Scanner と Printer (lib-neo-search.cpp は同じ問題を Alien DP とフィボナッチ探索で解く)。
#include <algorithm>
#include <vector>
#include "neo/algo/optimize/matching/path_matching.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int n, r;
  in >> n >> r;
  std::vector<long long> b(n);
  for (int i = 1; i < n; ++i) {
    long long a;
    in >> a;
    b[i - 1] += a, b[i] += a;
  }
  const auto best = path_matching(b);
  out << best[std::min(r, n - r)] << '\n';
}
