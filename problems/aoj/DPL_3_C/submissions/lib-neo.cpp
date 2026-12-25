#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/base/ds/tree/CartesianTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<long long> h(N);
 for(int i= 0; i < N; ++i) in >> h[i];
 CartesianTree ct(h);
 long long ans= 0;
 for(int i= 0; i < N; ++i) {
  auto [l, r]= ct.range(i);
  ans= max(ans, h[i] * (r - l));
 }
 out << ans << '\n';
 return 0;
}
