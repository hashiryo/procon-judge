#include <iostream>
#include <algorithm>
#include "neo/base/ds/set/RangeSet.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 int A[N];
 for(int i= 0; i < N; ++i) in >> A[i];
 RangeSet<int> rs;
 int cnt[N];
 fill_n(cnt, N, 0);
 int r= 0;
 for(; r < M; ++r) rs.insert(A[r]), ++cnt[A[r]];
 int ans= rs.mex(0);
 for(int l= 0; r < N; ++l, ++r) {
  if(--cnt[A[l]] == 0) rs.erase(A[l], A[l]);
  if(cnt[A[r]]++ == 0) rs.insert(A[r]);
  ans= min(ans, rs.mex(0));
 }
 out << ans << '\n';
 return 0;
}
