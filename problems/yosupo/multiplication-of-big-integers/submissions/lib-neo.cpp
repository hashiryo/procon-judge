#include "pj.hpp"
// Library Checker の big_integer/multiplication_of_big_integers を、NeoLibrary の
// BigInt (10^9 進法、積は 3 素数の NTT と Garner、neo/base/core/nt/BigInt.hpp) で解く。
// 10 進の文字列をそのまま受け、to_string で戻すだけ。
// T <= 2*10^5、1 つの数は 2*10^6 桁まで、全体で 4*10^6 桁まで。
// 写し (yosupo_389886.cpp) は 2^32 進法の多倍長で、積は自前の NTT。
#include "neo/base/core/nt/BigInt.hpp"

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  string out;
  while (t--) {
    const string a = read_token(), b = read_token();
    out += (BigInt(a) * BigInt(b)).to_string();
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
