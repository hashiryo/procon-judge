// https://yukicoder.me/problems/no/187
// x ≡ X_i (mod Y_i) を満たす最小の正整数を 10^9 + 7 で割った余りを出す。法は互いに素とは限らない。
// NeoLibrary の chinese_remainder_mod (法の最小公倍数が 2^64 を超えてもよい Garner の形) に、
// 「x と最小公倍数を法 10^9 + 7 で返す」形で解かせる。最小の正整数は、すべての X_i が 0 のとき
// 最小公倍数、それ以外は x そのもの。
#include <cstdio>
#include <vector>
#include "neo/base/core/nt/chinese_remainder.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using u32= unsigned;
using u64= unsigned long long;
signed main() {
 int n;
 in >> n;
 vector<u32> x(n), y(n);
 bool zero= true;
 for(int i= 0; i < n; ++i) {
  in >> x[i] >> y[i];
  x[i]%= y[i];
  if(x[i]) zero= false;
 }
 constexpr u64 MOD= 1000000007ull;
 auto res= chinese_remainder_mod<u32>(x.data(), y.data(), n, MOD);
 if(!res) out << ("-1") << '\n';
 else out << (zero ? res->second : res->first) << '\n';
}
