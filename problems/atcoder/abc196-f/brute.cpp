// abc196-f の愚直解。T を S の各位置にずらして 1 文字ずつ比べ、いちばん少ない不一致の数を出す。
// 畳み込みを使わないので、提出とは別の考え方になる。O(|S| |T|) なので、小さい入力でだけ使う。
#include <algorithm>
#include <cstdio>
#include <string>

int main() {
  static char buf_s[1000005], buf_t[1000005];
  if (scanf("%1000004s", buf_s) != 1) return 1;
  if (scanf("%1000004s", buf_t) != 1) return 1;
  const std::string s(buf_s), t(buf_t);
  const int n = int(s.size()), m = int(t.size());
  int best = m;
  for (int i = 0; i + m <= n; ++i) {
    int d = 0;
    for (int j = 0; j < m; ++j) d += s[i + j] != t[j];
    best = std::min(best, d);
  }
  printf("%d\n", best);
}
