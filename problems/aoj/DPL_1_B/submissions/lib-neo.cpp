// NeoLibrary の knapsack_01 (neo/algo/optimize/knapsack/knapsack_dp.hpp) を使う。重さの上限が小さいので、
// 重さで回す DP と価値で回す DP のうち表の小さいほうが選ばれる。入出力は NeoLibrary の Scanner と Printer。
#include <vector>
#include "neo/algo/optimize/knapsack/knapsack_dp.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int n, w;
  in >> n >> w;
  std::vector<long long> v(n);
  std::vector<int> wt(n);
  for (int i = 0; i < n; ++i) in >> v[i] >> wt[i];
  out << knapsack_01(v, wt, w) << '\n';
}
