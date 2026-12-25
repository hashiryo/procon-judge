// 森
// lib.cpp を NeoLibrary の HeavyLightDecomposition と Rerooting (どちらも森を辺の列で渡す) で書いたもの。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M, Q;
 in >> N >> M >> Q;
 vector<array<int, 2>> es(M);
 for(auto& [a, b]: es) in >> a >> b, --a, --b;
 HeavyLightDecomposition forest(N, es);
 vector<int> cnt(N);
 long long ans= 0;
 while(Q--) {
  int a, b;
  in >> a >> b;
  --a, --b;
  if(forest.connected(a, b)) ans+= forest.dist(a, b);
  else ++cnt[a], ++cnt[b];
 }
 using Data= array<long long, 2>;
 auto put_edge= [&](int, int, Data d) { return d[1]+= d[0], d; };
 auto op= [&](const Data& l, const Data& r) { return Data{l[0] + r[0], l[1] + r[1]}; };
 auto put_vertex= [&](int v, Data d) { return d[0]+= cnt[v], d; };
 Rerooting<Data> dp(N, es, put_edge, op, Data{0, 0}, put_vertex);
 constexpr long long INF= 1ll << 60;
 vector<long long> mn(N, INF);
 for(int v= N; v--;) {
  int u= forest.root(v);
  mn[u]= min(mn[u], dp[v][1]);
 }
 for(int i= 0; i < N; ++i)
  if(mn[i] != INF) ans+= mn[i];
 out << ans << '\n';
 return 0;
}
