// typical90 041 の愚直解。凸包を単調鎖で作り、その外接長方形の中の格子点を 1 つずつ、凸包の内か周上かを
// 調べて数える。格子点の数を Pick の定理で出さずに 1 つずつ数えるので、提出とは別の考え方になる。
// 外接長方形の面積ぶんの回数がかかるので、座標の範囲が小さい入力でだけ使う。
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <numeric>
#include <vector>

struct Point {
  long long x, y;
  bool operator<(const Point& o) const { return x != o.x ? x < o.x : y < o.y; }
  bool operator==(const Point& o) const { return x == o.x && y == o.y; }
};

static __int128 cross(const Point& o, const Point& a, const Point& b) {
  return (__int128)(a.x - o.x) * (b.y - o.y) - (__int128)(a.y - o.y) * (b.x - o.x);
}

int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  std::vector<Point> ps(n);
  for (int i = 0; i < n; ++i)
    if (scanf("%lld %lld", &ps[i].x, &ps[i].y) != 2) return 1;
  std::sort(ps.begin(), ps.end());
  ps.erase(std::unique(ps.begin(), ps.end()), ps.end());
  const int m = (int)ps.size();
  std::vector<Point> h(2 * m);
  int k = 0;
  for (int i = 0; i < m; ++i) {
    while (k >= 2 && cross(h[k - 2], h[k - 1], ps[i]) <= 0) --k;
    h[k++] = ps[i];
  }
  for (int i = m - 2, t = k + 1; i >= 0; --i) {
    while (k >= t && cross(h[k - 2], h[k - 1], ps[i]) <= 0) --k;
    h[k++] = ps[i];
  }
  h.resize(k - 1);
  unsigned long long total = 0;
  if (h.size() == 1) {
    total = 1;
  } else if (h.size() == 2) {
    long long dx = h[1].x - h[0].x, dy = h[1].y - h[0].y;
    total = (unsigned long long)std::gcd(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy) + 1;
  } else {
    long long minx = h[0].x, maxx = h[0].x, miny = h[0].y, maxy = h[0].y;
    for (const auto& p : h) {
      minx = std::min(minx, p.x);
      maxx = std::max(maxx, p.x);
      miny = std::min(miny, p.y);
      maxy = std::max(maxy, p.y);
    }
    for (long long x = minx; x <= maxx; ++x)
      for (long long y = miny; y <= maxy; ++y) {
        const Point p{x, y};
        bool inside = true;
        for (std::size_t i = 0; i < h.size() && inside; ++i)
          if (cross(h[i], h[(i + 1) % h.size()], p) < 0) inside = false;
        if (inside) ++total;
      }
  }
  printf("%llu\n", total - (unsigned long long)n);
}
