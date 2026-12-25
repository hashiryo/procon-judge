// abc306-e の愚直解。更新のたびに数列を降順に並べ替えて、上位 K 個の和を出す。O(Q N log N) なので小さい入力でだけ使う。
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>

int main() {
  int n, k, q;
  if (scanf("%d %d %d", &n, &k, &q) != 3) return 1;
  std::vector<long long> a(n, 0), b;
  for (int i = 0; i < q; ++i) {
    int x;
    long long y;
    if (scanf("%d %lld", &x, &y) != 2) return 1;
    a[x - 1] = y;
    b = a;
    std::sort(b.begin(), b.end(), std::greater<long long>());
    long long sum = 0;
    for (int j = 0; j < k; ++j) sum += b[j];
    printf("%lld\n", sum);
  }
}
