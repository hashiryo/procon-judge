#include <iostream>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<Point<int>> ps(N);
 for(auto& p: ps) in >> p;
 bool ok= false;
 for(int i= 0; i < N; ++i)
  for(int j= 0; j < i; ++j)
   for(int k= 0; k < j; ++k)
    if(!sgn(cross(ps[i] - ps[j], ps[k] - ps[j]))) ok= true;
 out << (ok ? "Yes" : "No") << '\n';
 return 0;
}
