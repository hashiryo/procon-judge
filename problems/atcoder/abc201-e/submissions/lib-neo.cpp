// bitwise xor
#include <algorithm>
#include <iostream>
#include "neo/base/core/algebra/GF2p64.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 int N;
 in >> N;
 PotentializedUnionFind<GF2p64> uf(N);
 for(int i= N - 1; i--;) {
  int u, v;
  GF2p64 w;
  in >> u >> v >> w;
  uf.unite(--u, --v, w);
 }
 Mint ans= 0;
 int cnt[60];
 fill_n(cnt, 60, 0);
 for(int i= N; i--;) {
  unsigned long long x= (unsigned long long)uf.potential(i);
  for(int k= 60; k--;) cnt[k]+= (x >> k) & 1;
 }
 for(int k= 60; k--;) ans+= Mint(cnt[k]) * (N - cnt[k]) * (1ll << k);
 out << ans << '\n';
 return 0;
}
