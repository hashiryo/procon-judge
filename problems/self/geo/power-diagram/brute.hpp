// 愚直解 (crosscheck 用)。各セルの壁と箱の辺の直線の交点をすべて作り、すべての半平面を満たす点を
// 集めて凸包を作る。小さい N (gen.py の seed 1000 以上) だけに使う。
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

struct Solver {
  using R = long double;
  struct P {
    R x, y;
  };
  int n;
  std::vector<P> ps;
  std::vector<R> ws;
  R x0, y0, x1, y1;
  std::vector<long double> ans;

  Solver(const vector<array<i64, 2>> &p, const vector<i64> &w, const array<i64, 4> &box) : n((int)p.size()) {
    ps.resize(n), ws.resize(n);
    for (int i = 0; i < n; ++i) {
      ps[i] = P{(R)p[i][0], (R)p[i][1]};
      ws[i] = (R)w[i];
    }
    x0 = (R)box[0], y0 = (R)box[1], x1 = (R)box[2], y1 = (R)box[3];
  }

  struct Half {
    R a, b, c;  // a x + b y <= c (相対座標)
  };

  static bool lt(const P &u, const P &v) { return u.x != v.x ? u.x < v.x : u.y < v.y; }
  static bool eq(const P &u, const P &v) { return u.x == v.x && u.y == v.y; }
  static R cross(const P &o, const P &a, const P &b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
  }

  void run() {
    ans.assign(n, (long double)0);
    for (int i = 0; i < n; ++i) {
      const P pi = ps[i];
      std::vector<Half> hs;
      bool hidden = false, skip = false;
      // 箱の 4 辺 (相対座標)。
      hs.push_back({1, 0, x1 - pi.x});
      hs.push_back({-1, 0, pi.x - x0});
      hs.push_back({0, 1, y1 - pi.y});
      hs.push_back({0, -1, pi.y - y0});
      for (int j = 0; j < n; ++j) {
        if (j == i) continue;
        if (ps[j].x == pi.x && ps[j].y == pi.y) {
          if (ws[j] > ws[i] || (ws[j] == ws[i] && j < i)) hidden = true;
          continue;
        }
        const R dx = ps[j].x - pi.x, dy = ps[j].y - pi.y;
        hs.push_back({2 * dx, 2 * dy, dx * dx + dy * dy - ws[j] + ws[i]});
      }
      if (hidden) continue;
      // すべての境界線の交点を集め、すべての半平面を満たすものを残す。
      std::vector<P> cand;
      const int m = (int)hs.size();
      for (int a = 0; a < m; ++a)
        for (int b = a + 1; b < m; ++b) {
          const R det = hs[a].a * hs[b].b - hs[a].b * hs[b].a;
          if(det == 0) continue;
          const P q{(hs[a].c * hs[b].b - hs[b].c * hs[a].b) / det, (hs[a].a * hs[b].c - hs[b].a * hs[a].c) / det};
          bool ok = true;
          for (int k = 0; k < m && ok; ++k) {
            const R lhs = hs[k].a * q.x + hs[k].b * q.y;
            const R tol = 1e-9L * (1 + fabsl(hs[k].c) + fabsl(hs[k].a * q.x) + fabsl(hs[k].b * q.y));
            if (lhs > hs[k].c + tol) ok = false;
          }
          if (ok) cand.push_back(q);
        }
      if (cand.size() < 3) continue;
      std::sort(cand.begin(), cand.end(), lt);
      cand.erase(std::unique(cand.begin(), cand.end(), eq), cand.end());
      if (cand.size() < 3) continue;
      // 凸包 (反時計回り、一直線の点は外す)。
      std::vector<P> h;
      for (const P &q : cand) {
        while (h.size() >= 2 && cross(h[h.size() - 2], h.back(), q) <= 0) h.pop_back();
        h.push_back(q);
      }
      const size_t lo = h.size();
      for (int k = (int)cand.size() - 2; k >= 0; --k) {
        const P &q = cand[k];
        while (h.size() > lo && cross(h[h.size() - 2], h.back(), q) <= 0) h.pop_back();
        h.push_back(q);
      }
      if (h.size() > 1) h.pop_back();
      if (h.size() < 3) continue;
      R a2 = 0;
      for (size_t k = 0; k < h.size(); ++k) {
        const P a = h[k], b = h[(k + 1) % h.size()];
        const P u{a.x - h[0].x, a.y - h[0].y}, v{b.x - h[0].x, b.y - h[0].y};
        a2 += u.x * v.y - u.y * v.x;
      }
      if (a2 > 0) ans[i] = (long double)(a2 / 2);
    }
  }

  const std::vector<long double> &answer() const { return ans; }
};
