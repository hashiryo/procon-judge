#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<998244353>;
 uint64_t n;
 cin >> n;
 cout << (Mint(1) / (Mint(2) - get_1<Mint>(n))).sum() << '\n';
 return 0;
}
