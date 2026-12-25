// 二部マッチング (分割 + 分割)。NeoLibrary の matroid_intersection と PartitionMatroid を使う。
#include <iostream>
#include <vector>
#include <numeric>
#include "neo/algo/optimize/matroid/matroid_intersection.hpp"
#include "neo/base/core/matroid/matroids.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 for(int m, n; in >> m >> n && m;) {
  vector<int> b(m), r(n), pl, pr;
  for(int i= 0; i < m; ++i) in >> b[i];
  for(int i= 0; i < n; ++i) in >> r[i];
  for(int i= 0; i < m; ++i)
   for(int j= 0; j < n; ++j)
    if(gcd(b[i], r[j]) > 1) pl.push_back(i), pr.push_back(j);
  out << matroid_intersection(PartitionMatroid(pl, vector(m, 1)), PartitionMatroid(pr, vector(n, 1))).size() << '\n';
 }
 return 0;
}
