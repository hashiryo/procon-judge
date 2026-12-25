// lib.cpp の ModInt と tables.hpp の gcd_convolve を NeoLibrary の ZMod と divisor_transform に替えたもの。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/divisor_transform.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9) + 7>;
 int H, W;
 in >> H >> W;
 if(H < W) swap(H, W);
 vector<Mint> h(H + 1), w(H + 1);
 for(int i= 1; i < H; i++) h[i]= H - i;
 for(int i= 1; i < W; i++) w[i]= W - i;
 auto a= gcd_convolve(h, w);
 Mint HH(H), WW(W);
 out << a[1] * 2 + WW * (HH - 1) + HH * (WW - 1) << '\n';
 return 0;
}
