#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include "neo/base/core/util/golden_search.hpp"
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 int N, K;
 in >> N >> K;
 vector<Point<R>> ps(N);
 for(int i= 0; i < N; ++i) in >> ps[i];
 auto score= [&](const Point<R>& p) {
  vector<R> dis(N);
  for(int i= 0; i < N; ++i) dis[i]= dist(ps[i], p);
  sort(dis.rbegin(), dis.rend());
  R ret= 0;
  for(int i= 0; i < K; ++i) ret+= dis[i];
  return ret;
 };
 auto f= [&](R x) {
  auto g= [&](R y) { return score({x, y}); };
  return golden_search<false>(g, -1000.0, 1000.0).second;
 };
 out.fixed(10), out <<golden_search<false>(f, -1000.0, 1000.0).second << '\n';
 return 0;
}
