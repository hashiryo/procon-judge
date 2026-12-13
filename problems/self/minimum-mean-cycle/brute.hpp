#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <utility>
#include <vector>

// 愚直解 (提出ではない)。閉路の番号がいちばん小さい頂点を始点にして、単純閉路を全部列挙し、平均の最小を取る。
// 参照実装と seed 1000 以上の小さい入力で突き合わせる。
namespace mmc_brute_internal {
struct Brute {
  int n;
  std::vector<std::vector<std::pair<int, long long>>> out;
  std::vector<char> used;
  bool found = false;
  long long best_num = 0, best_den = 1;

  explicit Brute(int n_) : n(n_), out(n_), used(n_) {}

  void add(int u, int v, long long w) { out[u].push_back({v, w}); }

  void consider(long long num, long long len) {
    if (!found || (__int128)num * best_den < (__int128)best_num * len) best_num = num, best_den = len, found = true;
  }

  void dfs(int start, int v, long long sum, int len) {
    for (const auto &[to, w] : out[v]) {
      if (to == start) consider(sum + w, len + 1);
      else if (to > start && !used[to]) used[to] = 1, dfs(start, to, sum + w, len + 1), used[to] = 0;
    }
  }

  std::optional<std::pair<long long, long long>> solve() {
    for (int s = 0; s < n; ++s) {
      std::fill(used.begin(), used.end(), 0);
      used[s] = 1;
      dfs(s, s, 0, 0);
    }
    if (!found) return std::nullopt;
    long long g = best_num < 0 ? -best_num : best_num, b = best_den;
    while (b) {
      const long long t = g % b;
      g = b, b = t;
    }
    return std::pair<long long, long long>{best_num / g, best_den / g};
  }
};
}  // namespace mmc_brute_internal

inline std::optional<std::pair<long long, long long>> run(int n, const std::vector<std::array<long long, 3>> &es) {
  mmc_brute_internal::Brute b(n);
  for (const auto &e : es) b.add((int)e[0], (int)e[1], e[2]);
  return b.solve();
}
