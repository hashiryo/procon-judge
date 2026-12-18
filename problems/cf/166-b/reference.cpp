// 期待出力を作る参照実装。A を反時計回りに直し、B の頂点を 1 つずつ扇形の二分探索で見る。
// B の頂点がすべて A の内部 (周上でない) なら YES。A が凸なので、頂点が内側なら B も内側に入る。
// 小さい入力では brute.cpp (O(NM)) と pj testdata crosscheck で突き合わせてある。
#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>
using namespace std;
using ll = long long;
using i128 = __int128_t;

static i128 cross3(const pair<ll, ll> &o, const pair<ll, ll> &a, const pair<ll, ll> &b) {
  return (i128)(a.first - o.first) * (b.second - o.second) - (i128)(a.second - o.second) * (b.first - o.first);
}

// A (反時計回り、狭義凸) の内部に厳密に入るか。
static bool strict_inside(const vector<pair<ll, ll>> &a, ll x, ll y) {
  const int n = (int)a.size();
  const pair<ll, ll> p{x, y};
  if (p == a[0]) return false;
  // 角が v0 -> v1 の外か、v0 -> v_{n-1} の外なら外。同じ向きなら辺の上 (周上)。
  if (cross3(a[0], a[1], p) <= 0) return false;
  if (cross3(a[0], a[n - 1], p) >= 0) return false;
  int lo = 1, hi = n - 1;
  while (hi - lo > 1) {
    const int mid = (lo + hi) / 2;
    if (cross3(a[0], a[mid], p) >= 0) lo = mid;
    else hi = mid;
  }
  const i128 b = cross3(a[lo], a[hi], p), c = cross3(a[hi], a[0], p);
  if (b <= 0 || c < 0) return false;  // 辺の上 (b = 0) は周上
  if (c == 0 && hi == n - 1) return false;  // 辺 (0, n-1) の上
  return true;
}

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<pair<ll, ll>> a(n);
  for (auto &p : a) scanf("%lld %lld", &p.first, &p.second);
  i128 area = 0;
  for (int i = 0; i < n; ++i) area += cross3({0, 0}, a[i], a[(i + 1) % n]);
  if (area < 0) reverse(a.begin(), a.end());
  int m;
  if (scanf("%d", &m) != 1) return 1;
  bool ok = true;
  for (int i = 0; i < m; ++i) {
    ll x, y;
    scanf("%lld %lld", &x, &y);
    ok &= strict_inside(a, x, y);
  }
  puts(ok ? "YES" : "NO");
  return 0;
}
