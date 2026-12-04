#include "pj.hpp"
// Library Checker の big_integer/division_of_hex_big_integers を、NeoLibrary の
// BinaryBigInt (2^32 進法、neo/base/core/nt/BinaryBigInt.hpp) で解く。
// A と B を from_hex で読み、割り算の商と余りを to_hex で戻す (A >= 0、B >= 1)。
// 16 進の 8 文字が u32 の 1 桁にそのまま入るので、基数の変換が要らない。
// T <= 1600000、1 つの数は 16^1600000 未満、全体で 3.2*10^6 文字まで。
#include "neo/base/core/nt/BinaryBigInt.hpp"

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  string out;
  while (t--) {
    const BinaryBigInt a = BinaryBigInt::from_hex(read_token()), b = BinaryBigInt::from_hex(read_token());
    BinaryBigInt q, r;
    divmod(a, b, q, r);
    out += q.to_hex();
    out.push_back(' ');
    out += r.to_hex();
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
