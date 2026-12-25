#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 string S, T;
 in >> S >> T;
 S+= S, T+= T;
 RollingHash rhS(S), rhT(T);
 vector<RollingHash::Sub> rh(N);
 for(int i= 0; i < N; ++i) rh[i]= rhS.sub(i, i + N);
 stable_sort(rh.begin(), rh.end());
 long long ans= 0;
 for(int i= 0; i < N; ++i) ans+= upper_bound(rh.begin(), rh.end(), rhT.sub(i, i + N)) - rh.begin();
 out << ans << '\n';
 return 0;
}
