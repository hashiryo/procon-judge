#include <iostream>
#include <algorithm>
#include "neo/base/ds/set/RangeSet.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long D, Q;
 in >> D >> Q;
 RangeSet<long long, true> rs;
 long long ans= 0;
 while(Q--) {
  long long A, B;
  in >> A >> B;
  rs.insert(A, B);
  auto cs= rs.covered_by(A, B);
  ans= max(ans, cs.length());
  out << ans << '\n';
 }
 return 0;
}
