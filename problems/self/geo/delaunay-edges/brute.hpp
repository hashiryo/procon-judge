#pragma once
// 愚直解 (突き合わせ用)。各点の組 (i, j) について、i, j と他の k を通る円で、ほかの点を中に含まないものが
// あるかを見る。一般位置の小さい入力 (n <= 16) 向け。
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
inline std::vector<std::pair<int, int>> run_edges(const std::vector<std::array<long long, 2>> &ps) {
  const int n = (int)ps.size();
  std::vector<std::pair<int, int>> es;
  auto cross = [&](int i, int j, int k) -> __int128 {
    return (__int128)(ps[j][0] - ps[i][0]) * (ps[k][1] - ps[i][1]) -
           (__int128)(ps[j][1] - ps[i][1]) * (ps[k][0] - ps[i][0]);
  };
  auto inside = [&](int i, int j, int k, int l) -> bool {
    // (i, j, k) の向きが正なら、l が円の中にあるとき行列式は負。一般位置なので 0 は無い。
    __int128 ax = ps[j][0] - ps[i][0], ay = ps[j][1] - ps[i][1];
    __int128 bx = ps[k][0] - ps[i][0], by = ps[k][1] - ps[i][1];
    __int128 cx = ps[l][0] - ps[i][0], cy = ps[l][1] - ps[i][1];
    __int128 a2 = ax * ax + ay * ay, b2 = bx * bx + by * by, c2 = cx * cx + cy * cy;
    __int128 det = a2 * (bx * cy - by * cx) - b2 * (ax * cy - ay * cx) + c2 * (ax * by - ay * bx);
    return cross(i, j, k) > 0 ? det < 0 : det > 0;
  };
  if (n == 2) return {{0, 1}};
  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      bool ok = false;
      for (int k = 0; k < n && !ok; ++k) {
        if (k == i || k == j || cross(i, j, k) == 0) continue;
        bool empty = true;
        for (int l = 0; l < n; ++l) {
          if (l == i || l == j || l == k) continue;
          if (inside(i, j, k, l)) {
            empty = false;
            break;
          }
        }
        if (empty) ok = true;
      }
      if (ok) es.push_back({i, j});
    }
  }
  return es;
}

struct Solver {
  std::vector<std::array<long long, 2>> ps;
  std::vector<std::pair<int, int>> es;
  explicit Solver(const std::vector<std::array<long long, 2>> &p) : ps(p) {}
  void run() { es = run_edges(ps); }
  std::vector<std::pair<int, int>> edges() const { return es; }
};
