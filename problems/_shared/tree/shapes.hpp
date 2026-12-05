#pragma once
// 木の形の生成器。テストデータ (gen.py) と、NeoLibrary の道具の乱択の突き合わせで使う。
// 形は道 (path)、星 (star)、ほうき (broom)、毛虫 (caterpillar)、完全二分木 (binary)、完全 k 分木 (k_ary)、乱択 (random) の 7 つ。
// どの形も、親の列は根が 0 で親が子より小さい (p_i < i) で、0-indexed で返す。
// relabel で番号を一様乱択に付け直せて、keep_root なら根を 0 に保つ。
// edges の flip で辺の向きを (子, 親) に変えられる。
// 乱数は splitmix64 で、Python の shapes.py と同じ種から同じ列を出す。
// 乱数を引くのは文の中で 1 つずつにして、関数の引数の中では引かない。g++ と clang++ で引数の評価の順が違うため。
#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace treegen {

// splitmix64。同じ種から C++ と Python で同じ列を出す。
struct Rng {
  std::uint64_t state;
  explicit Rng(std::uint64_t seed) : state(seed) {}
  std::uint64_t next() {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }
  // [0, n) の一様乱数。n は 1 以上。
  int uniform(int n) { return int(next() % std::uint64_t(n)); }
};

// 形の名前。parents に渡す。
enum class Shape { path, star, broom, caterpillar, binary, k_ary, random };

// 道。i の親は i - 1。
inline std::vector<int> parents_path(int n) {
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) par[i] = i - 1;
  return par;
}

// 星。根 0 に全部がぶら下がる。
inline std::vector<int> parents_star(int n) {
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) par[i] = 0;
  return par;
}

// ほうき。道を n / 3 ほど進んでから、残りを道の終点にまとめて付ける。
inline std::vector<int> parents_broom(int n) {
  const int m = std::max(2, n / 3);
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) par[i] = (i < m ? i - 1 : m - 1);
  return par;
}

// 毛虫。道の各頂点に葉を 1 枚ずつぶら下げる。前半が道、後半が葉。
inline std::vector<int> parents_caterpillar(int n) {
  const int m = std::max(2, n / 2);
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) par[i] = (i < m ? i - 1 : i - m);
  return par;
}

// 完全二分木。i の親は (i - 1) / 2。
inline std::vector<int> parents_binary(int n) {
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) par[i] = (i - 1) / 2;
  return par;
}

// 完全 k 分木。i の親は (i - 1) / k。k = 1 は道になる。
inline std::vector<int> parents_k_ary(int n, int k) {
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) par[i] = (i - 1) / k;
  return par;
}

// 乱択。deep_percent の割合で親を i - 1 にして深い形にし、残りは [0, i) から一様に選ぶ。
inline std::vector<int> parents_random(Rng& rng, int n, int deep_percent) {
  std::vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) {
    const int r = rng.uniform(100);
    if (r < deep_percent) par[i] = i - 1;
    else par[i] = rng.uniform(i);
  }
  return par;
}

// 形を選んで親の列を作る。k は k_ary だけ、deep_percent は random だけで使う。
inline std::vector<int> parents(Shape shape, int n, Rng& rng, int k = 2, int deep_percent = 50) {
  switch (shape) {
    case Shape::path:
      return parents_path(n);
    case Shape::star:
      return parents_star(n);
    case Shape::broom:
      return parents_broom(n);
    case Shape::caterpillar:
      return parents_caterpillar(n);
    case Shape::binary:
      return parents_binary(n);
    case Shape::k_ary:
      return parents_k_ary(n, k);
    case Shape::random:
      return parents_random(rng, n, deep_percent);
  }
  return {};
}

// 番号を一様乱択に付け直す。keep_root なら根の番号を 0 に保ち、ほかの番号だけを混ぜる。
// 付け直したあとは親が子より小さいとは限らない。keep_root は根が 0 の親の列 (形の出力) に使う。
inline std::vector<int> relabel(Rng& rng, const std::vector<int>& par, bool keep_root) {
  const int n = int(par.size());
  std::vector<int> perm(n);
  for (int i = 0; i < n; ++i) perm[i] = i;
  // Fisher-Yates。keep_root のときは 1 以降だけを混ぜる。
  for (int i = n - 1; i > (keep_root ? 0 : -1); --i) {
    const int j = keep_root ? 1 + rng.uniform(i) : rng.uniform(i + 1);
    std::swap(perm[i], perm[j]);
  }
  std::vector<int> res(n, -1);
  for (int v = 0; v < n; ++v) {
    const int pv = par[v];
    res[perm[v]] = (pv == -1 ? -1 : perm[pv]);
  }
  return res;
}

// 辺の列。flip なら (子, 親)、そうでなければ (親, 子) の向き。並びは子の番号の昇順。
inline std::vector<std::array<int, 2>> edges(const std::vector<int>& par, bool flip = false) {
  std::vector<std::array<int, 2>> es;
  es.reserve(par.size());
  for (int v = 0; v < int(par.size()); ++v) {
    if (par[v] == -1) continue;
    if (flip) es.push_back({v, par[v]});
    else es.push_back({par[v], v});
  }
  return es;
}

}  // namespace treegen
