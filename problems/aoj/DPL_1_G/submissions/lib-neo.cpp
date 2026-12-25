// NeoLibrary の knapsack_bounded (neo/algo/optimize/knapsack/knapsack_dp.hpp) を使う。重さを w_i で割った余りごとに
// 分け、単調な両端キューで遷移の最大をずらす。入出力は NeoLibrary の Scanner と Printer。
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
  std::vector<int> wt(n), m(n);
  for (int i = 0; i < n; ++i) in >> v[i] >> wt[i] >> m[i];
  out << knapsack_bounded(v, wt, m, w) << '\n';
}
