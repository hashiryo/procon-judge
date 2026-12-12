// cses-3355 のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 各行の 4 つの非負整数 a, b, c, d が n = a^2 + b^2 + c^2 + d^2 を満たすことを確かめる。
// 組は 1 つに決まらないので、期待出力とは比べない。
#include <cstdio>
using namespace std;
using u64 = unsigned long long;

int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  if (!in || !out) return 2;
  int t;
  if (fscanf(in, "%d", &t) != 1) return 2;
  for (int i = 0; i < t; ++i) {
    unsigned n;
    if (fscanf(in, "%u", &n) != 1) return 2;
    u64 v[4];
    for (int j = 0; j < 4; ++j)
      if (fscanf(out, "%llu", &v[j]) != 1)
        return fprintf(stderr, "%d 問目: 4 つの整数を読めません\n", i + 1), 1;
    u64 s = 0;
    for (int j = 0; j < 4; ++j) {
      if (v[j] > 4000000ull)
        return fprintf(stderr, "%d 問目: %llu は大きすぎます\n", i + 1, v[j]), 1;
      s += v[j] * v[j];
    }
    if (s != n)
      return fprintf(stderr, "%d 問目: 平方の和が n = %u と違います\n", i + 1, n), 1;
  }
  char extra[8];
  if (fscanf(out, "%7s", extra) == 1) return fprintf(stderr, "余計な出力があります\n"), 1;
  return 0;
}
