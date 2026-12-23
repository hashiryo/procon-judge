// 期待出力を作る参照実装。部分和を bitset で全部求め、合計の半分以上で最小のものを出す。
// 空でない部分和を並べた列は、空集合の 0 を足すと合計について対称になるので、その真ん中が答えになる。
#include <bitset>
#include <cstdio>
using namespace std;
static bitset<2000 * 2000 + 1> dp;
int main() {
  int n, s = 0;
  if (scanf("%d", &n) != 1) return 1;
  dp[0] = 1;
  for (int i = 0; i < n; ++i) {
    int a;
    if (scanf("%d", &a) != 1) return 1;
    dp |= dp << a, s += a;
  }
  int x = (s + 1) / 2;
  while (!dp[x]) ++x;
  printf("%d\n", x);
}
