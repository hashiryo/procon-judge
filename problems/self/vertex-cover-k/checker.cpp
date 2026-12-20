// self-vertex-cover-k のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// ハーネス (base.cpp) が返した頂点の列を確かめてから、正しければ頂点の数を、覆えなければ -1 を、
// 正しくなければ invalid を出力する。正しい被覆の大きさは 1 つに決まらないので、整数の値 (頂点の数) は
// 期待出力と比べず、被覆があるかないかだけを見る。両方とも整数 (被覆がある)、または両方とも -1 なら
// 正解。invalid や、あるかないかの食い違いは不正解。
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace std;

namespace {
int fail(const char *msg) {
  fprintf(stderr, "%s\n", msg);
  return 1;
}
// 出力を 1 つのトークンとして読む。0 なら読めないか余りがある、1 なら読めた (数は *num)、2 なら invalid。
int parse(FILE *f, long long *num) {
  char tok[64], extra[8];
  if (fscanf(f, "%63s", tok) != 1) return 0;
  if (fscanf(f, "%7s", extra) == 1) return 0;
  if (strcmp(tok, "invalid") == 0) return 2;
  char *end = nullptr;
  const long long v = strtoll(tok, &end, 10);
  if (tok[0] == '\0' || *end != '\0' || v < -1) return 0;
  *num = v;
  return 1;
}
}  // namespace

int main(int argc, char **argv) {
  if (argc != 4) return fail("引数は入力、提出の出力、期待出力の 3 つ");
  FILE *fa = fopen(argv[2], "r");
  if (!fa) return fail("提出の出力を開けない");
  long long actual = 0;
  const int actual_kind = parse(fa, &actual);
  fclose(fa);
  if (actual_kind == 2) return fail("提出が invalid を出した (被覆が正しくない)");
  if (actual_kind != 1) return fail("提出の出力が読めない");
  FILE *fe = fopen(argv[3], "r");
  if (!fe) return fail("期待出力を開けない");
  long long expected = 0;
  const int expected_kind = parse(fe, &expected);
  fclose(fe);
  if (expected_kind == 2) return fail("期待出力が invalid を出した");
  if (expected_kind != 1) return fail("期待出力が読めない");
  if ((actual >= 0) != (expected >= 0)) return fail("被覆があるかないかが期待出力と食い違う");
  return 0;
}
