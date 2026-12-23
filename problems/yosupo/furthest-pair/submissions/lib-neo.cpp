#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 Printer out;
 int T;
 in >> T;
 while(T--) {
  int N;
  in >> N;
  vector<Point<int>> ps(N);
  in >> ps;
  auto [p0, p1]= farthest_pair(ps);
  int ans0= -1, ans1= -1;
  for(int i= N; i--;) {
   if(ps[i] == p0 && ans0 == -1) ans0= i;
   else if(ps[i] == p1 && ans1 == -1) ans1= i;
  }
  out.print(ans0, ans1);
 }
 return 0;
}
