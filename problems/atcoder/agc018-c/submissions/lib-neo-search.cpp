#include <iostream>
#include <algorithm>
#include "neo/base/core/util/min_lconvex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
// O(MAX_A log log MAX_A)
signed main() {
 int x[3], n= 0;
 for(int j= 0; j < 3; j++) in >> x[j], n+= x[j];
 int c[n][3];
 for(int i= 0; i < n; i++)
  for(int j= 0; j < 3; j++) in >> c[i][j];
 auto f= [&](const std::vector<int>& q) {
  long long ret= 0;
  for(int i= 0; i < n; i++) ret+= max({c[i][0] - q[0], c[i][1] - q[1], c[i][2] - q[2]});
  for(int j= 0; j < 3; j++) ret+= 1LL * x[j] * q[j];
  return ret;
 };
 out << min_lconvex<int, long long>(f, {0, 0, 0}, 1 << 29).first << '\n';
 return 0;
}
