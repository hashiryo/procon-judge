// lib.cpp の compress、UnionFind、RangeToRangeGraph を NeoLibrary のものにした。アルゴリズムは変えない。
// 今の Library の compress は列を sort と unique で縮めて座標を引く関数を返すが、Neo の compress は列を順位に
// 置き換えて、重複を除いた値を返す。UnionFind の leader は find に当たる。
#include <algorithm>
#include <deque>
#include <iostream>
#include <vector>
#include "neo/base/core/util/compress.hpp"
#include "neo/base/ds/graph/RangeToRangeGraph.hpp"
#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> x(N), y(N);
 for(int i= 0; i < N; ++i) in >> x[i] >> y[i];
 vector<int> vx(x), vy(y);
 auto xs= compress(vx), ys= compress(vy);
 for(int i= 0; i < N; ++i) x[i]= vx[i], y[i]= vy[i];
 const int X= xs.size(), Y= ys.size();
 vector<vector<int>> x2i(X), y2i(Y);
 for(int i= 0; i < N; ++i) x2i[x[i]].push_back(i), y2i[y[i]].push_back(i);
 UnionFind uf(N);
 for(int z= X; z--;)
  for(int i= x2i[z].size(); --i;) uf.unite(x2i[z][i], x2i[z][i - 1]);
 for(int z= Y; z--;)
  for(int i= y2i[z].size(); --i;) uf.unite(y2i[z][i], y2i[z][i - 1]);
 vector<int> lx(N, N + 1), rx(N, -1), ly(N, N + 1), ry(N, -1);
 for(int i= 0; i < N; ++i) {
  int r= uf.find(i);
  lx[r]= min(lx[r], x[i]), rx[r]= max(rx[r], x[i]);
  ly[r]= min(ly[r], y[i]), ry[r]= max(ry[r], y[i]);
 }
 RangeToRangeGraph<int> r2r(N + X + Y);
 for(int i= 0; i < N; ++i) {
  if(rx[i] == -1) continue;
  r2r.add_from_range(N + lx[i], N + rx[i] + 1, i, 0);
  r2r.add_to_range(i, N + lx[i], N + rx[i] + 1, 1);
  r2r.add_from_range(N + X + ly[i], N + X + ry[i] + 1, i, 0);
  r2r.add_to_range(i, N + X + ly[i], N + X + ry[i] + 1, 1);
 }
 const int n= r2r.n;
 auto adj= adjacency_edge(n, r2r.es, Dir::forward);
 deque<int> dq;
 const int s= uf.find(0), g= uf.find(N - 1);
 static constexpr int INF= 1 << 30;
 vector<int> dist(n, INF);
 vector<char> used(n, 0);
 dist[s]= 0;
 dq.push_back(s);
 while(!dq.empty()) {
  int v= dq.front();
  dq.pop_front();
  if(v == g) break;
  if(used[v]) continue;
  used[v]= true;
  for(int e: adj[v]) {
   int u= r2r.es[e][0] ^ r2r.es[e][1] ^ v;
   int w= r2r.weight[e];
   if(dist[u] > dist[v] + w) {
    dist[u]= dist[v] + w;
    if(w) dq.push_back(u);
    else dq.push_front(u);
   }
  }
 }
 out << (dist[g] == INF ? -1 : dist[g]) << '\n';
 return 0;
}
