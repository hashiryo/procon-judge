#include <array>
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/optimize/clique/clique.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<998244353>;
 int N, M;
 cin >> N >> M;
 vector<Mint> x(N);
 for(int i= 0; i < N; ++i) cin >> x[i];
 vector<array<int, 2>> es(M);
 for(auto& e: es) cin >> e[0] >> e[1];
 Mint ans= 0;
 enumerate_cliques(N, es, [&](const auto& clique) {
  Mint prod= 1;
  for(auto i: clique) prod*= x[i];
  ans+= prod;
 });
 cout << ans << '\n';
 return 0;
}
