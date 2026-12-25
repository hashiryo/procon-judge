// より厳しい制約: http://codeforces.com/contest/622/problem/F
// NeoLibrary の ZMod、pow_table、interpolate_iota。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/pow_table.hpp"
#include "neo/algo/compute/poly/lagrange.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 long long n, k;
 in >> n >> k;
 auto pws= pow_table<Mint>(k + 1, k);
 for(int i= 0; i < k + 1; ++i) pws[i + 1]+= pws[i];
 out << lagrange::interpolate_iota<Mint>(pws, n) << '\n';
 return 0;
}
