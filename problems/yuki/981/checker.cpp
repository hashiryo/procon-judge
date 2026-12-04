// yuki-981 のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 問題は x^k ≡ a (mod p) の解を 1 つ求めるもので、答えが一意でない (根の選び方を決めていない)。
// 解の有無は期待出力に合わせ、解があるときは提出の x が 0 <= x < p で x^k ≡ a (mod p) を満たすかを確かめる。
// 解が無いときは -1 だけを認める。
#include <cstdio>
#include <cstring>
using namespace std;
using u64 = unsigned long long;
using u128 = unsigned __int128;
static u64 mul_mod(u64 a, u64 b, u64 p) { return (u64)((u128)a * b % p); }
static u64 pow_mod(u64 a, u64 e, u64 p) {
  u64 r = 1 % p;
  while (e) {
    if (e & 1) r = mul_mod(r, a, p);
    a = mul_mod(a, a, p);
    e >>= 1;
  }
  return r;
}
static bool read_token(FILE* f, char* buf) {
  return fscanf(f, "%31s", buf) == 1;
}
// 10 進の数字だけからなるトークンを u64 に読む。符号や桁以外があれば false。
static bool parse_u64(const char* s, u64& v) {
  if (!*s) return false;
  v = 0;
  for (int i = 0; s[i]; ++i) {
    if (s[i] < '0' || '9' < s[i]) return false;
    v = v * 10 + (u64)(s[i] - '0');
  }
  return true;
}
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  FILE* ans = fopen(argv[3], "r");
  if (!in || !out || !ans) return 2;
  int t;
  if (fscanf(in, "%d", &t) != 1) return 2;
  for (int tc = 0; tc < t; ++tc) {
    u64 p, k, a;
    if (fscanf(in, "%llu %llu %llu", &p, &k, &a) != 3) return 2;
    char exp_buf[32];
    if (!read_token(ans, exp_buf)) return 2;
    char got_buf[32];
    if (!read_token(out, got_buf))
      return fprintf(stderr, "%d 番目の出力が足りません\n", tc + 1), 1;
    if (strcmp(exp_buf, "-1") == 0) {
      if (strcmp(got_buf, "-1") != 0)
        return fprintf(stderr, "%d 番目: 解が無いのに %s を出しています\n", tc + 1, got_buf), 1;
      continue;
    }
    u64 x;
    if (!parse_u64(got_buf, x))
      return fprintf(stderr, "%d 番目: 解があるのに %s を出しています\n", tc + 1, got_buf), 1;
    if (x >= p)
      return fprintf(stderr, "%d 番目: x = %llu が 0 <= x < p の外です\n", tc + 1, x), 1;
    if (pow_mod(x, k, p) != a % p)
      return fprintf(stderr,
                     "%d 番目: x = %llu は x^k ≡ a (mod p) を満たしません (p = %llu, k = %llu, a = %llu)\n",
                     tc + 1, x, p, k, a),
             1;
  }
  char extra[32];
  if (read_token(out, extra))
    return fprintf(stderr, "出力が %d 個より多いです\n", t), 1;
  return 0;
}
