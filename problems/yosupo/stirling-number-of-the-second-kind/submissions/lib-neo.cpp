// NeoLibrary の pow_table と Factorial、畳み込みで第 2 種スターリング数 S(N, k) を出す。
// 今の Library の lib.cpp (mylib/fft/sequences.hpp の stirling_second) と同じ算法:
// S(N, k) = 1/k! Σ_{i<=k} (-1)^(k-i) C(k, i) i^N を、i^N / i! と (-1)^i / i! の畳み込みで作る。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/nt/pow_table.hpp"
using namespace std;
signed main() {
 Scanner in;
 PrinterSimd out;
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 Factorial<Mint> fac(N + 1);
 auto pw= pow_table<Mint>(N, N);
 vector<Mint> a(N + 1), b(N + 1);
 for(int i= 0; i <= N; i++) {
  a[i]= pw[i] * fac.finv(i);
  b[i]= (i & 1) ? -fac.finv(i) : fac.finv(i);
 }
 auto c= convolve(a, b);
 c.resize(N + 1);
 out.print(c);
 return 0;
}
