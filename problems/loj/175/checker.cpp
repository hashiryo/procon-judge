// loj-175 のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 各問 (a, p) について、提出の x が 0 なら x^3 ≡ a (mod p) に解が無いこと、0 でなければ
// 1 <= x < p かつ x^3 ≡ a (mod p) であることを確かめる。p は奇素数で a は 0 でない。
// 解が無いことは、gcd(3, p - 1) = g として a^{(p-1)/g} ≠ 1 で判定する
// (p ≡ 2 (mod 3) なら g = 1 で、どの a にも解がある)。
#include <cstdio>
using namespace std;
using u64 = unsigned long long;
using u128 = unsigned __int128;

namespace {
u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = u64(u128(r) * a % m);
    a = u64(u128(a) * a % m);
  }
  return r;
}
}

int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  if (!in || !out) return 2;
  int t;
  if (fscanf(in, "%d", &t) != 1) return 2;
  for (int i = 0; i < t; ++i) {
    u64 a, p, x;
    if (fscanf(in, "%llu %llu", &a, &p) != 2) return 2;
    if (fscanf(out, "%llu", &x) != 1)
      return fprintf(stderr, "%d 問目の解を読めません\n", i + 1), 1;
    if (x == 0) {
      const u64 g = (p - 1) % 3 == 0 ? 3 : 1;
      if (pow_mod(a, (p - 1) / g, p) == 1)
        return fprintf(stderr, "%d 問目: x^3 ≡ a (mod p) に解があります (a = %llu、p = %llu) が 0 を出しています\n",
                       i + 1, a, p), 1;
      continue;
    }
    if (x >= p)
      return fprintf(stderr, "%d 問目: 解 %llu が p = %llu 以上です\n", i + 1, x, p), 1;
    if (pow_mod(x, 3, p) != a % p)
      return fprintf(stderr, "%d 問目: 解 %llu の 3 乗が a と違います (a = %llu、p = %llu)\n",
                     i + 1, x, a, p), 1;
  }
  char extra[8];
  if (fscanf(out, "%7s", extra) == 1) return fprintf(stderr, "余計な出力があります\n"), 1;
  return 0;
}
