#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/algo/optimize/knapsack/Knapsack.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 Knapsack<int64_t, int64_t> K;
 int N;
 int64_t W;
 in >> N >> W;
 for(int i= 0; i < N; ++i) {
  int64_t v, w;
  in >> v >> w;
  K.add(v, w);
 }
 K.build();
 out << K.solve(W) << '\n';
 return 0;
}
