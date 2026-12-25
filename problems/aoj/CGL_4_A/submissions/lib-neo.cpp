#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<Point<int>> ps(n);
 for(auto& p: ps) in >> p;
 Convex<int> g(ps, false);
 n= g.size();
 out << n << '\n';
 int st= 0;
 for(int i= 0; i < n; ++i)
  if(g[st].y > g[i].y || (g[st].y == g[i].y && g[st].x > g[i].x)) st= i;
 for(int i= 0, j= st; i < n; ++i, j= g.next(j)) out << g[j].x << " " << g[j].y << '\n';
 return 0;
}
