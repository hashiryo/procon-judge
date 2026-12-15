// aoj-GRL_4_B のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 提出の並びが [0, n) の順列で、どの辺 (s, t) でも s が t より前にあることを確かめる。
// 答えは 1 つに決まらないので、期待出力 (参照実装の並び) は読まない。
#include <cstdio>
#include <vector>
using namespace std;
namespace {
int fail(const char *msg, int a = -1, int b = -1) {
  fprintf(stderr, msg, a, b);
  return 1;
}
}  // namespace

int main(int argc, char **argv) {
  if (argc < 4) return 2;
  FILE *in = fopen(argv[1], "r");
  FILE *out = fopen(argv[2], "r");
  if (!in || !out) return 2;
  int n, m;
  if (fscanf(in, "%d %d", &n, &m) != 2) return 2;
  vector<int> s(m), t(m);
  for (int i = 0; i < m; ++i)
    if (fscanf(in, "%d %d", &s[i], &t[i]) != 2) return 2;
  vector<int> got(n), pos(n, -1);
  for (int i = 0; i < n; ++i) {
    if (fscanf(out, "%d", &got[i]) != 1) return fail("頂点の並びが %d 個に足りません\n", n);
    if (got[i] < 0 || got[i] >= n) return fail("頂点の番号 %d が 0 以上 %d 未満ではありません\n", got[i], n);
    if (pos[got[i]] != -1) return fail("頂点 %d が 2 回出ています\n", got[i]);
    pos[got[i]] = i;
  }
  int extra;
  if (fscanf(out, "%d", &extra) == 1) return fail("出力が多すぎます\n");
  for (int i = 0; i < m; ++i)
    if (pos[s[i]] >= pos[t[i]]) return fail("辺 %d -> %d が逆順です\n", s[i], t[i]);
  return 0;
}
