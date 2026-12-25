#include <iostream>
#include <vector>
#include "neo/algo/compute/poly/polynomial_matrix.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
// n! = Π_{i=0}^{n-1} (1 + i) を、1x1 の多項式行列 M(x) = 1 + x の積として、等差数列の上の値ベースの
// baby-step giant-step (√n の手間) で求める。n >= 法なら n! は 0 (法は素数)。
signed main() {
 static constexpr int MOD= 1e9 + 7;
 using K= ZMod<MOD>;
 long long n;
 in >> n;
 if (n >= MOD) {
  out << 0 << '\n';
 } else {
  const vector<vector<vector<K>>> m= {{{K(1), K(1)}}};
  out << polynomial_matrix_prod(m, (unsigned long long)n)[0][0].val() << '\n';
 }
 return 0;
}
