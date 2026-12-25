// arc017-d の愚直解。製造数の列をそのまま持ち、メンテナンスは区間の値を 1 つずつ足し、ツアーは区間の値を
// 前から順に gcd でまとめる。階差の列もセグメント木も使わないので、参照実装とは別の書き方になる。
// O(NM) なので、小さい入力でだけ使う。
#include <cstdio>
#include <numeric>
#include <vector>

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<long long> a(n);
  for (auto& v : a)
    if (scanf("%lld", &v) != 1) return 1;
  int m;
  if (scanf("%d", &m) != 1) return 1;
  for (int i = 0; i < m; ++i) {
    long long t;
    int l, r;
    if (scanf("%lld %d %d", &t, &l, &r) != 3) return 1;
    if (t == 0) {
      long long g = 0;
      for (int j = l - 1; j < r; ++j) g = std::gcd(g, a[j]);
      printf("%lld\n", g);
    } else {
      for (int j = l - 1; j < r; ++j) a[j] += t;
    }
  }
}
