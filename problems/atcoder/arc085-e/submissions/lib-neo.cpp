// NeoLibrary の BinaryOptimization (neo/algo/optimize/burn_bury/BinaryOptimization.hpp) で解く。宝石 i を割るなら x_i = 1 と
// し、残すと a_i 円もらえることを、x_i = 0 の費用 -a_i にする。割る宝石の集合は倍数について閉じているので、i の倍数 j に
// ついて、x_i = 1 かつ x_j = 0 の組に大きな費用を置いて禁じる。
#include <iostream>
#include <vector>
#include "neo/algo/optimize/burn_bury/BinaryOptimization.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 const long long INF= 1e18;
 BinaryOptimization<long long> bo(n);
 for(int i= 0; i < n; ++i) {
  long long a;
  in >> a;
  bo.add(i, -a, 0);
 }
 for(int i= 1; i <= n; ++i)
  for(int j= 2 * i; j <= n; j+= i) bo.add(i - 1, j - 1, 0, 0, INF, 0);
 out << -*bo.solve() << '\n';
}
