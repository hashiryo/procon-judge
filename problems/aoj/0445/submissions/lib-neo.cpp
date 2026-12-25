#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<Point<int>> ps(N);
 for(int i= 0; i < N; ++i) in >> ps[i];
 auto area= [&](int i, int j, int k) { return Polygon<int>({ps[i % N], ps[j % N], ps[k % N]}).area2(); };
 Polygon g(ps);
 auto all= g.area2(), val= area(0, 1, 2), ans= abs(all - val * 2);
 for(int l= 0, r= 3; r < N * 2; ++r) {
  val+= area(l, r - 1, r);
  for(; r - l >= 3 && val > all - val; ++l) val-= area(l, l + 1, r);
  ans= min(ans, abs(all - val * 2));
 }
 out.fixed(1), out <<0.5 * ans << '\n';
 return 0;
}
