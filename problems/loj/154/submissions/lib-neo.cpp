#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/set_fps/composite.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Z= ZMod<998244353>;
 int n, m, k;
 in >> n >> m >> k;
 vector<Z> f(1 << n);
 for(int s; m--;) in >> s, f[s]+= 1;
 vector<Z> F(k + 1, Z(1));
 out << sps::egf_comp(F, f)[(1 << n) - 1] << '\n';
 return 0;
}
