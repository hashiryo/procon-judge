#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/base/core/util/compress.hpp"
#include "neo/base/ds/set/RangeSet.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 int A[N];
 for(int i= 0; i < N; ++i) in >> A[i];
 vector<int> vec(A, A + N);
 auto xs= compress(vec);
 int n= xs.size();
 vector<int> group[n];
 for(int i= 0; i < N; ++i) group[vec[i]].push_back(i);
 RangeSet<int> rs;
 int ans= 0;
 for(int i= n; i--;) {
  if(xs[i] == 0) break;
  for(int j: group[i]) rs.insert(j);
  ans= max(ans, (int)rs.size());
 }
 out << ans << '\n';
 return 0;
}
