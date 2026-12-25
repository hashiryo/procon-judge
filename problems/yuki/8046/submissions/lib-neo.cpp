// NeoLibrary の fps::inv (neo/base/core/poly/fps.hpp) で 1/(1 - Σ x^(a_i)) の x^K の係数を出す。
// 今の Library の lib.cpp (mylib/fft/fps_inv.hpp) と同じ算法。法 1e9+7 は NTT に使える素数では
// ないので、畳み込みは多素数の CRT の核 (neo/base/core/convolve/crt.hpp) が既定になる。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int K;
 in >> K;
 int N;
 in >> N;
 using Mint= ZMod<1000000007>;
 vector<int> xs(N);
 int mx= 0;
 for(int i= 0; i < N; i++) in >> xs[i], mx= max(mx, xs[i]);
 vector<Mint> f(max(K, mx) + 1, Mint());
 for(int x: xs) f[x]= -1;
 f[0]= 1;
 auto ans= fps::inv(f, K + 1);
 out << ans[K] << '\n';
 return 0;
}
