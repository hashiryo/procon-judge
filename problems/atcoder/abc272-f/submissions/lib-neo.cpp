#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N;
 cin >> N;
 string S, T;
 cin >> S >> T;
 S+= S, T+= T;
 RollingHash rhS(S), rhT(T);
 vector<RollingHash::Sub> rh(N);
 for(int i= 0; i < N; ++i) rh[i]= rhS.sub(i, i + N);
 stable_sort(rh.begin(), rh.end());
 long long ans= 0;
 for(int i= 0; i < N; ++i) ans+= upper_bound(rh.begin(), rh.end(), rhT.sub(i, i + N)) - rh.begin();
 cout << ans << '\n';
 return 0;
}
