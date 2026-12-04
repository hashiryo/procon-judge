#include "pj.hpp"
// Library Checker の big_integer/division_of_hex_big_integers を、NeoLibrary の
// BinaryBigInt (2^32 進法、neo/base/core/nt/BinaryBigInt.hpp) で解く。
// A と B を Scanner で読み (BinaryBigInt の read は 16 進)、割り算の商と余りを Printer で書く
// (A >= 0、B >= 1)。16 進の 8 文字が u32 の 1 桁にそのまま入るので、基数の変換が要らない。
// T <= 1600000、1 つの数は 16^1600000 未満、全体で 3.2*10^6 文字まで。
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/BinaryBigInt.hpp"

signed main() {
  Scanner in;
  Printer out;
  int t = in.read();
  while (t--) {
    BinaryBigInt a = in.read();
    BinaryBigInt b = in.read();
    BinaryBigInt q, r;
    divmod(a, b, q, r);
    out << q << ' ' << r << '\n';
  }
}
