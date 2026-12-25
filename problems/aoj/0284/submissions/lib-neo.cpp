#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<Point<int>> ps(N);
 for(int i= 0; i < N; ++i) in >> ps[i];
 int ord[N];
 iota(ord, ord + N, 0), sort(ord, ord + N, [&](int i, int j) { return ps[i] < ps[j]; });
 static constexpr int INF= 5e8;
 int dp[N + 1][N][N][N], pre[N + 1][N][N][N];
 for(int k= 2; k <= N; ++k)
  for(int i= N; i--;)
   for(int j= N; j--;)
    for(int l= N; l--;) dp[k][i][j][l]= INF;
 for(int i= N; i--;)
  for(int j= i; j--;) dp[2][i][i][j]= 0;
 for(int k= 3; k <= N; ++k)
  for(int i= N; i--;) {
   auto o= ps[ord[i]];
   for(int j= 0; j <= i; ++j) {
    auto p= ps[ord[j]];
    for(int l= i; l--;) {
     if(j == l) continue;
     if(dp[k - 1][i][j][l] == INF) continue;
     auto q= ps[ord[l]];
     for(int m= i; m--;) {
      if(j == m || l == m) continue;
      auto r= ps[ord[m]];
      if(ccw(p, q, r) != Ccw::counter_clockwise) continue;
      if(ccw(q, r, o) != Ccw::counter_clockwise) continue;
      int a= cross(r - q, o - q) + dp[k - 1][i][j][l];
      if(dp[k][i][l][m] > a) dp[k][i][l][m]= a, pre[k][i][l][m]= j;
     }
    }
   }
  }
 int Q;
 in >> Q;
 while(Q--) {
  int k;
  in >> k;
  int mn= INF, ii= -1, jj= -1, ll= -1;
  for(int i= N; i--;)
   for(int j= i; j--;)
    for(int l= i; l--;)
     if(mn > dp[k][i][j][l]) mn= dp[k][i][j][l], ii= i, jj= j, ll= l;
  if(ii == -1) {
   out << "NA" << '\n';
   continue;
  }
  vector<int> ch;
  for(int kk= k; kk >= 3; --kk) {
   ch.push_back(ord[ll]);
   int p= pre[kk][ii][jj][ll];
   ll= jj, jj= p;
  }
  ch.push_back(ord[ll]), ch.push_back(ord[ii]);
  reverse(ch.begin(), ch.end());
  int st= 0;
  for(int i= 0; i < k; ++i)
   if(auto p= ps[ch[st]], q= ps[ch[i]]; p.y > q.y || (p.y == q.y && p.x > q.x)) st= i;
  for(int i= 0; i < k; ++i) out << ch[(i + st) % k] + 1 << " \n"[i + 1 == k];
 }
 return 0;
}
