// yuki-1420 のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 問題は X_{A_j} xor X_{B_j} = Y_j を満たす 0 <= X_i < 2^30 の組を 1 つ求めるもので、答えが一意でない。
// 解の有無は期待出力に合わせ、解があるときは提出の X_i が 0 <= X_i < 2^30 で全ての報告を満たすかを確かめる。
// 解が無いときは -1 だけを認める。
#include <cstdio>
#include <cstring>
#include <vector>
using namespace std;
using u64 = unsigned long long;
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  FILE* ans = fopen(argv[3], "r");
  if (!in || !out || !ans) return 2;
  int n, m;
  if (fscanf(in, "%d %d", &n, &m) != 2) return 2;
  vector<int> as(m), bs(m);
  vector<u64> ys(m);
  for (int j = 0; j < m; ++j)
    if (fscanf(in, "%d %d %llu", &as[j], &bs[j], &ys[j]) != 3) return 2;
  char exp_buf[32];
  if (fscanf(ans, "%31s", exp_buf) != 1) return 2;
  if (strcmp(exp_buf, "-1") == 0) {
    char got_buf[32];
    if (fscanf(out, "%31s", got_buf) != 1)
      return fprintf(stderr, "解が無いのに出力がありません\n"), 1;
    if (strcmp(got_buf, "-1") != 0)
      return fprintf(stderr, "解が無いのに %s を出しています\n", got_buf), 1;
    char extra[32];
    if (fscanf(out, "%31s", extra) == 1)
      return fprintf(stderr, "-1 のあとに余計な出力があります\n"), 1;
    return 0;
  }
  const u64 LIM = 1ull << 30;
  vector<u64> x(n);
  for (int i = 0; i < n; ++i)
    if (fscanf(out, "%llu", &x[i]) != 1)
      return fprintf(stderr, "%d 番目の町の家の数 (X_i) を読めません\n", i + 1), 1;
  for (int i = 0; i < n; ++i)
    if (x[i] >= LIM)
      return fprintf(stderr, "X_%d = %llu が 0 <= X_i < 2^30 の外です\n", i + 1, x[i]), 1;
  for (int j = 0; j < m; ++j)
    if ((x[as[j] - 1] ^ x[bs[j] - 1]) != ys[j])
      return fprintf(stderr,
                     "%d 番目の報告 (A = %d, B = %d, Y = %llu) を満たしません: X_A xor X_B = %llu\n",
                     j + 1, as[j], bs[j], ys[j], x[as[j] - 1] ^ x[bs[j] - 1]),
             1;
  char extra[32];
  if (fscanf(out, "%31s", extra) == 1)
    return fprintf(stderr, "%d 個より多い出力があります\n", n), 1;
  return 0;
}
