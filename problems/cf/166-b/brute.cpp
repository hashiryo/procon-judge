// 愚直解 (crosscheck 用)。B の頂点ごとに、A のすべての辺の左側に厳密にあるかを見る O(NM)。
// 小さい入力だけに使う。
#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>
using namespace std;
using ll = long long;
using i128 = __int128_t;

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<pair<ll, ll>> a(n);
  for (auto &p : a) scanf("%lld %lld", &p.first, &p.second);
  i128 area = 0;
  for (int i = 0; i < n; ++i) area += (i128)a[i].first * a[(i + 1) % n].second - (i128)a[i].second * a[(i + 1) % n].first;
  if (area < 0) reverse(a.begin(), a.end());
  int m;
  if (scanf("%d", &m) != 1) return 1;
  bool ok = true;
  for (int i = 0; i < m; ++i) {
    ll x, y;
    scanf("%lld %lld", &x, &y);
    for (int j = 0; j < n; ++j) {
      const i128 c = (i128)(a[(j + 1) % n].first - a[j].first) * (y - a[j].second) -
                     (i128)(a[(j + 1) % n].second - a[j].second) * (x - a[j].first);
      if (c <= 0) ok = false;  // 辺の上も内側でない
    }
  }
  puts(ok ? "YES" : "NO");
  return 0;
}
