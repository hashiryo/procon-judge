// 参照実装。N <= 5000 では、箱の多角形から始めて、各壁の半平面で 1 本ずつ切り取る (Sutherland–Hodgman)。
// 壁は p_i を引いた相対座標 y で 2 y . d <= |d|^2 - w_j + w_i (d = p_j - p_i)。
// 1 セルあたり O(N * 多角形の頂点数) で、乱択では平均の頂点数が小さいので N = 2000 でも回る。
// N > 5000 では NeoLibrary の power_diagram の整数の入力の版 (3 次元凸包の下側の面から作る O(N log N)) を
// 使う。Sutherland–Hodgman の O(N^2 log N) では N = 10^5 のケースの期待出力を作れないため。
// 整数の入力の版は N <= 5000 で Sutherland–Hodgman と面積・隠れた点が一致することを確かめてある。
#pragma once
#include <array>
#include <vector>
#include "neo/algo/compute/geo/power_diagram.hpp"

struct Solver {
  using R = long double;
  struct P {
    R x, y;
  };
  int n;
  std::vector<P> ps;
  std::vector<R> ws;
  std::vector<Point<long long>> ips;
  std::vector<long long> iws;
  R x0, y0, x1, y1;
  std::vector<long double> ans;

  Solver(const vector<array<i64, 2>> &p, const vector<i64> &w, const array<i64, 4> &box) : n((int)p.size()) {
    ps.resize(n), ws.resize(n), ips.resize(n), iws.resize(n);
    for (int i = 0; i < n; ++i) {
      ps[i] = P{(R)p[i][0], (R)p[i][1]};
      ws[i] = (R)w[i];
      ips[i] = Point<long long>{p[i][0], p[i][1]};
      iws[i] = w[i];
    }
    x0 = (R)box[0], y0 = (R)box[1], x1 = (R)box[2], y1 = (R)box[3];
  }

  void run_fast() {
    const Convex<R> bx(std::vector<Point<R>>{{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}});
    const auto cells = power_diagram(ips, iws, bx);
    ans.assign(n, (long double)0);
    for (int i = 0; i < n; ++i) {
      const auto &c = cells[i];
      if (c.size() < 3) continue;
      R a2 = 0;
      for (size_t k = 0; k < c.size(); ++k) {
        const P a{c[k].x, c[k].y}, b{c[(k + 1) % c.size()].x, c[(k + 1) % c.size()].y};
        const P u{a.x - c[0].x, a.y - c[0].y}, v{b.x - c[0].x, b.y - c[0].y};
        a2 += u.x * v.y - u.y * v.x;
      }
      if (a2 > 0) ans[i] = (long double)(a2 / 2);
    }
  }

  // 多角形 (反時計回り) を { (x, y) : dx x + dy y <= c2 } で切る。
  static void clip(std::vector<P> &poly, R dx, R dy, R c2) {
    const int m = (int)poly.size();
    std::vector<P> out;
    out.reserve(m + 1);
    auto push = [&](const P &q) {
      if (out.empty() || out.back().x != q.x || out.back().y != q.y) out.push_back(q);
    };
    for (int k = 0; k < m; ++k) {
      const P a = poly[k], b = poly[(k + 1) % m];
      const R fa = c2 - (dx * a.x + dy * a.y), fb = c2 - (dx * b.x + dy * b.y);
      const int sa = fa > 0 ? 1 : fa < 0 ? -1 : 0;
      const int sb = fb > 0 ? 1 : fb < 0 ? -1 : 0;
      if (sa >= 0) push(a);
      if ((sa > 0 && sb < 0) || (sa < 0 && sb > 0)) {
        const R t = fa / (fa - fb);
        push(P{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t});
      }
    }
    if (out.size() > 1 && out.front().x == out.back().x && out.front().y == out.back().y) out.pop_back();
    poly.swap(out);
  }

  void run() {
    if (n > 5000) {
      run_fast();
      return;
    }
    ans.assign(n, (long double)0);
    for (int i = 0; i < n; ++i) {
      const P pi = ps[i];
      const P rg[4] = {{x0 - pi.x, y0 - pi.y}, {x1 - pi.x, y0 - pi.y}, {x1 - pi.x, y1 - pi.y}, {x0 - pi.x, y1 - pi.y}};
      std::vector<P> poly(rg, rg + 4);
      bool hidden = false;
      for (int j = 0; j < n && !poly.empty(); ++j) {
        if (j == i) continue;
        if (ps[j].x == pi.x && ps[j].y == pi.y) {
          if (ws[j] > ws[i] || (ws[j] == ws[i] && j < i)) {
            hidden = true;
            poly.clear();
          }
          continue;
        }
        const R dx = ps[j].x - pi.x, dy = ps[j].y - pi.y;
        const R c2 = (dx * dx + dy * dy - ws[j] + ws[i]) / 2;
        clip(poly, dx, dy, c2);
      }
      if (hidden || poly.size() < 3) continue;
      R a2 = 0;
      for (size_t k = 0; k < poly.size(); ++k) {
        const P a = poly[k], b = poly[(k + 1) % poly.size()];
        const P u{a.x - poly[0].x, a.y - poly[0].y}, v{b.x - poly[0].x, b.y - poly[0].y};
        a2 += u.x * v.y - u.y * v.x;
      }
      if (a2 > 0) ans[i] = (long double)(a2 / 2);
    }
  }

  const std::vector<long double> &answer() const { return ans; }
};
