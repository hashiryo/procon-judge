// OEIS A054473, 実装サボり
// NeoLibrary の ZMod、berlekamp_massey、linear_recurrence。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/compute/poly/berlekamp_massey.hpp"
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 vector<Mint> a= {1, 1, 3, 5, 10, 15, 29, 41, 68, 98, 147, 202, 291, 386, 528, 688, 906, 1151, 1480, 1841, 2310, 2833, 3484, 4207, 5099, 6076, 7259, 8562, 10104, 11796};
 long long S;
 in >> S;
 out << linear_recurrence(berlekamp_massey(a), a, S - 6) << '\n';
 return 0;
}
