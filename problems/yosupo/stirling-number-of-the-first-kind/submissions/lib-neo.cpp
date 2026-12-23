// NeoLibrary の fps (neo/base/core/poly/fps.hpp の inv と exp) と Factorial で
// 符号付き第 1 種スターリング数 s(N, k) を出す。
// 今の Library の lib.cpp (mylib/fft/sequences.hpp の stirling_first) と同じ算法:
// べき和 S_k = Σ_{n<N} n^k を (e^{Nx} - 1)/(e^x - 1) の係数から作り、
// x(x-1)...(x-N+1) = exp(-Σ_{k>=1} S_k x^k / k) の係数を読む。
#include <algorithm>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/poly/fps.hpp"
using namespace std;
signed main() {
 Scanner in;
 PrinterSimd out;
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 Factorial<Mint> fac(N + 1);
 // S_k の母関数 (e^{Nx} - 1)/(e^x - 1) = b/a。a[i] = 1/(i+1)!、b[i] = N^(i+1)/(i+1)!。
 vector<Mint> a(N + 1), b(N + 1);
 Mint pw= Mint(N);
 for(int i= 0; i <= N; i++) a[i]= fac.finv(i + 1), b[i]= pw * fac.finv(i + 1), pw*= N;
 auto ia= fps::inv(a, N + 1);
 auto q= convolve_range(ia, b, 0, N + 1);
 // q[k] * k! が S_k (k >= 1)。exp の係数を k で割るので、あらかじめ -S_k / k にする。
 vector<Mint> e(N + 1);
 Mint fact= 1;
 for(int k= 1; k <= N; k++) fact*= k, e[k]= -q[k] * fact * fac.inv(k);
 auto ans= fps::exp(e, N + 1);
 reverse(ans.begin(), ans.end());
 out.print(ans);
 return 0;
}
