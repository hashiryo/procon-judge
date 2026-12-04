#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<998244353>;
 long long N, M;
 cin >> N >> M;
 cout << get_1<Mint>(M).pow(N).sum() << '\n';
 return 0;
}
