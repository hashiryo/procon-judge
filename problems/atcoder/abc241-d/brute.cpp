// abc241-d の愚直解。数列を配列に持ち、クエリごとに全部走査して条件にかなう値を集め、k 番目を選ぶ。
// 順序つきの木を使わないので、提出とは別の考え方になる。O(Q^2) なので、小さい入力でだけ使う。
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>

int main() {
  int q;
  if (scanf("%d", &q) != 1) return 1;
  std::vector<long long> a, buf;
  a.reserve(q);
  for (int i = 0; i < q; ++i) {
    int t, k = 0;
    long long x;
    if (scanf("%d %lld", &t, &x) != 2) return 1;
    if (t == 1) {
      a.push_back(x);
      continue;
    }
    if (scanf("%d", &k) != 1) return 1;
    buf.clear();
    for (long long v : a)
      if (t == 2 ? v <= x : v >= x) buf.push_back(v);
    if (int(buf.size()) < k) {
      puts("-1");
      continue;
    }
    if (t == 2)
      std::nth_element(buf.begin(), buf.begin() + (k - 1), buf.end(), std::greater<long long>());
    else
      std::nth_element(buf.begin(), buf.begin() + (k - 1), buf.end());
    printf("%lld\n", buf[k - 1]);
  }
}
