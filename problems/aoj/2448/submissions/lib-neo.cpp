#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/SegmentArrangement.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(10);
 using R= long double;
 int N;
 in >> N;
 vector<Point<R>> ps(N);
 for(int i= 0; i < N; ++i) in >> ps[i];
 vector<Segment<R>> ss;
 for(int i= N; --i;) ss.emplace_back(ps[i - 1], ps[i]);
 SegmentArrangement sa(ss);
 R ans= 0;
 for(int f= sa.face_size(); f--;)
  if(R a= sa.area(f); a > 0) ans+= a;
 out << ans << '\n';
 return 0;
}
