// https://atcoder.jp/contests/abc239/tasks/abc239_h
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 int N, M;
 in >> N >> M;
 auto hsum= [&](int) -> Mint { return N; };
 auto gsum= [&](int x) -> Mint { return max(0, N - x); };
 DirichletSeries<Mint> H(M, hsum), G(M, gsum);
 out << (H / G).sum() << '\n';
 return 0;
}
