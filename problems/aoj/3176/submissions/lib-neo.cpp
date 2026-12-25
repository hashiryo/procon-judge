#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/SegmentArrangement.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 vector<Point<int>> ps(N);
 for(auto& p: ps) in >> p;
 vector<Segment<int>> ss(M);
 for(int i= 0; i < M; ++i) {
  int u, v;
  in >> u >> v;
  ss[i]= Segment<int>(ps[--u], ps[--v]);
 }
 SegmentArrangement<int> sa(ss);
 long long ans= 0;
 for(int f= sa.face_size(); f--;) ans= max(ans, (long long)sa.area2(f));
 out << ans << '\n';
 return 0;
}
