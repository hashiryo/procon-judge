#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/set_fps/zeta.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Z= ZMod<998244353>;
 constexpr int n= 1 << 16;
 int N, K;
 in >> N >> K;
 vector<Z> a(n);
 for(int i= 0, A; i < K; ++i) in >> A, a[A]+= 1;
 sps::hadamard(a);
 for(auto& x: a) x= x == Z(1) ? Z(N) : (x.pow(N) - 1) / (x - 1) * x;
 sps::hadamard(a);
 Z all= K == 1 ? Z(N) : (Z(K).pow(N) - 1) / (K - 1) * K;
 out << all - a[0] / n << '\n';
 return 0;
}
