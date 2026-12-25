// NeoLibrary の畳み込み (neo/base/core/convolve/crt.hpp の Crt) で Fibonacci 風の列の
// 自分自身との積を出す。今の Library の lib.cpp (mylib/fft/convolve.hpp) と同じ算法。
// 法 1e9+7 は NTT に使える素数ではないので Crt を使う。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<1000000007>;
 Mint p;
 in >> p;
 const int q_max= 2000000;
 vector<Mint> a(q_max);
 a[0]= 0, a[1]= 1;
 for(int i= 2; i < q_max; i++) a[i]= p * a[i - 1] + a[i - 2];
 auto b= convolve<Crt>(a, a);
 b.resize(q_max + 1);
 int Q;
 in >> Q;
 while(Q--) {
  int q;
  in >> q;
  out << b[q - 2] << '\n';
 }
 return 0;
}
