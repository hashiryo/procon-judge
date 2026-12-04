#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/base/core/util/compress.hpp"
#include "neo/base/ds/set/RangeSet.hpp"

using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N;
 cin >> N;
 int A[N];
 for(int i= 0; i < N; ++i) cin >> A[i];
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
 cout << ans << '\n';
 return 0;
}
