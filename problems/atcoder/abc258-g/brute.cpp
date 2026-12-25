// abc258-g の愚直解。i < j < k の 3 重のループで、3 つの辺がある組を数える。ビット列の AND や popcount を
// 使わずに 1 組ずつ確かめるので、提出とは別の考え方になる。O(N^3) なので、小さい N でだけ使う。
#include <cstdio>
#include <string>
#include <vector>

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<std::string> a(n);
  for (int i = 0; i < n; ++i) {
    std::vector<char> buf(n + 1);
    if (scanf("%s", buf.data()) != 1) return 1;
    a[i] = buf.data();
  }
  long long ans = 0;
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) {
      if (a[i][j] != '1') continue;
      for (int k = j + 1; k < n; ++k)
        if (a[i][k] == '1' && a[j][k] == '1') ++ans;
    }
  printf("%lld\n", ans);
}
