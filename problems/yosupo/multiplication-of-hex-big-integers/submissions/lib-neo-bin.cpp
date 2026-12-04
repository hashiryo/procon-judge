#include "pj.hpp"
// Library Checker の big_integer/multiplication_of_hex_big_integers を、NeoLibrary の
// BinaryBigInt (2^32 進法、neo/base/core/nt/BinaryBigInt.hpp) で解く。
// 16 進の文字列は Scanner で読み (BinaryBigInt の read は 16 進)、積を Printer で書く。
// 16 進の 8 文字が u32 の 1 桁にそのまま入るので、基数の変換が要らない。積は 3 素数の NTT。
// T <= 160000、1 つの数の絶対値は 16^1600000 未満、全体で 3.2*10^6 文字まで。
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
    out << (a * b) << '\n';
  }
}
