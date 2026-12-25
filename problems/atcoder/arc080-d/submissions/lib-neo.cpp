// https://atcoder.jp/contests/arc080/tasks/arc080_d
// NeoLibrary の min_weight_perfect_matching (neo/algo/optimize/matching/weighted_matching.hpp) で解く。
#include <iostream>
#include <vector>
#include "neo/algo/optimize/matching/weighted_matching.hpp"
#include "neo/base/core/nt/is_prime.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> x(N);
 for(int i= 0; i < N; ++i) in >> x[i];
 vector<int> vs= {x[0]};
 for(int i= 1; i < N; ++i)
  if(x[i] - x[i - 1] > 1) vs.push_back(x[i - 1] + 1), vs.push_back(x[i]);
 vs.push_back(x[N - 1] + 1);
 const int m= vs.size();
 EdgeList es(m);
 vector<int> w;
 for(int i= 0; i < m; ++i)
  for(int j= i + 1; j < m; ++j) {
   const int k= vs[j] - vs[i];
   es.add_edge(i, j), w.push_back(k & 1 ? is_prime(k) ? 1 : 3 : 2);
  }
 out << min_weight_perfect_matching(m, es.es, w)->weight << '\n';
 return 0;
}
