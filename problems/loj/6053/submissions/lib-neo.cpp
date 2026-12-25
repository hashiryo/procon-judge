#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/count/nt/sum_on_primes.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<1000000007>;
 long long n;
 in >> n;
 if(n == 1) return out << 1 << '\n', 0;
 auto Ps= sums_of_powers_on_primes<Mint>(n, 1);
 auto x= Ps[1] - Ps[0];
 x.add(2, 2);
 auto f= [](long long p, int c) { return p ^ c; };
 out << multiplicative_sum<Mint>(x, f) << '\n';
 return 0;
}
