// abc250-e の愚直解。各クエリで A の先頭 x 項と B の先頭 y 項をそれぞれ並べて重複を除き、集合として比べる。
// 先頭の集合のハッシュは使わないので、参照実装とは別の書き方になる。O(Q N log N) なので、小さい入力でだけ使う。
#include <algorithm>
#include <cstdio>
#include <vector>

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<long long> a(n), b(n);
  for (auto& v : a)
    if (scanf("%lld", &v) != 1) return 1;
  for (auto& v : b)
    if (scanf("%lld", &v) != 1) return 1;
  int q;
  if (scanf("%d", &q) != 1) return 1;
  for (int i = 0; i < q; ++i) {
    int x, y;
    if (scanf("%d %d", &x, &y) != 2) return 1;
    std::vector<long long> sa(a.begin(), a.begin() + x), sb(b.begin(), b.begin() + y);
    std::sort(sa.begin(), sa.end());
    sa.erase(std::unique(sa.begin(), sa.end()), sa.end());
    std::sort(sb.begin(), sb.end());
    sb.erase(std::unique(sb.begin(), sb.end()), sb.end());
    puts(sa == sb ? "Yes" : "No");
  }
}
