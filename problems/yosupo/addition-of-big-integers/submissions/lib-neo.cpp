#include "pj.hpp"
// Library Checker の big_integer/addition_of_big_integers を、NeoLibrary の
// BigInt (10^9 進法、neo/base/core/nt/BigInt.hpp) で解く。
// 10 進の文字列は Scanner で読み (BigInt の read は 10 進)、和を Printer で書く。
// T <= 2*10^5、1 つの数は 2*10^6 桁まで、全体で 4*10^6 桁まで。
// 写し (yosupo_390082.cpp) は 2^32 進法の多倍長で、基数の変換を速い読み込みで行う。
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/BigInt.hpp"

signed main() {
  Scanner in;
  Printer out;
  int t = in.read();
  while (t--) {
    BigInt a = in.read(), b = in.read();
    a += b;
    out << a << '\n';
  }
}
