#include "pj.hpp"
// Library Checker の big_integer/multiplication_of_hex_big_integers を、NeoLibrary の
// BinaryBigInt (2^32 進法、neo/base/core/nt/BinaryBigInt.hpp) で解く。
// 16 進の文字列は from_hex で読み、積を to_hex で戻す。16 進の 8 文字が u32 の 1 桁にそのまま入るので、
// 基数の変換が要らない。積は 3 素数の NTT。
// T <= 160000、1 つの数の絶対値は 16^1600000 未満、全体で 3.2*10^6 文字まで。
#include "neo/base/core/nt/BinaryBigInt.hpp"

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  string out;
  while (t--) {
    const string a = read_token(), b = read_token();
    out += (BinaryBigInt::from_hex(a) * BinaryBigInt::from_hex(b)).to_hex();
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
