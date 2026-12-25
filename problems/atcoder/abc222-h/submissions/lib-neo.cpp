// NeoLibrary の ZMod と sparse_fps::pow (neo/base/core/poly/sparse_fps.hpp)。長さ N を渡す。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/sparse_fps.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 auto F= sparse_fps::pow<Mint>({1, 3, 1}, 2 * N, N);
 out << F[N - 1] / N << '\n';
 return 0;
}
