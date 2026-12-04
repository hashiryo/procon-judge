#pragma once
// ブロックの組の最頻値の表を持たない、O(n) の記憶域の方式。
// 値ごとの出現位置の列と、その中での番号を使う。
//
// 全体の最頻値の回数 F が小さければ、位置ごとの層 (layer) を持つ。層 f の位置 i には、
// i から始めて f 個の同じ値を含む最短の区間の右端 E_f(i) を置く。E_f(i) は f について単調で、
// [l, r) の最頻値の回数は E_f(l) <= r となる最大の f になる。E_f(l) - 1 の位置の値が、
// その回数だけ出る値の 1 つなので、答えも取り出せる。層は n * F 個で、n * F が 2^26 以下の
// ときだけ使う (n = 10^5、F = 371 で 148 MB)。
//
// F が大きいときは、間隔 s = k (値の種類数) ごとの頻度表 (k 個の数を並べたもの) を持つ
// (Durocher と Morrison の 4.1 節の、s を k にとる形)。空間は n + k 個ほどで、1 クエリは O(k + s)。
// どちらの道も、先のクエリを読まずに 1 問ずつ答える。
//
// 参考文献: S. Durocher, J. Morrison, "Linear-Space Data Structures for Range Mode Query in
// Arrays", arXiv:1101.4068 (2011) の 4.1 節と 4.2 節。
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include "pj.hpp"
#include "common.hpp"

struct Solver {
  range_mode_impl::Occurrence occ;
  int n = 0, F = 0;
  bool layered = true;
  // 層の道: layers[i * F + f] = E_{f+1}(i)。
  std::vector<std::uint32_t> layers;
  // 頻度表の道: 間隔 s ごとの頻度表と、クエリの作業用。
  int s = 1;
  std::vector<int> tables, counts;

  explicit Solver(const std::vector<int> &a) : occ(a), n(occ.n) {
    for (int id = 0; id < occ.k; ++id) F = std::max(F, occ.off[id + 1] - occ.off[id]);
    layered = (long long)n * F <= (1LL << 26);
    if (layered)
      build_layers();
    else
      build_freq_tables();
  }

  // 層を、i を大きい方から見て作る。cur[f] は E_{f+1}(i + 1)、a[i] の f + 1 番目の出現で下げる。
  void build_layers() {
    const std::uint32_t inf = std::uint32_t(n) + 1;
    layers.assign((std::size_t)n * F, inf);
    std::vector<std::uint32_t> cur(F, inf);
    for (int i = n - 1; i >= 0; --i) {
      const int id = occ.ids[i], rk = occ.rank[i];
      const int avail = std::min(occ.off[id + 1] - rk, F);
      for (int f = 0; f < avail; ++f) {
        const std::uint32_t q = std::uint32_t(occ.pos[rk + f]) + 1;
        if (q < cur[f]) cur[f] = q;
      }
      std::memcpy(layers.data() + (std::size_t)i * F, cur.data(), sizeof(std::uint32_t) * F);
    }
  }

  void build_freq_tables() {
    s = std::max(1, std::min(occ.k, n));
    const int t = n / s + 1;
    tables.assign((std::size_t)t * occ.k, 0);
    std::vector<int> c(occ.k, 0);
    for (int p = s; p <= n; p += s) {
      for (int i = p - s; i < p; ++i) ++c[occ.ids[i]];
      std::memcpy(tables.data() + (std::size_t)(p / s) * occ.k, c.data(), sizeof(int) * occ.k);
    }
    counts.assign(occ.k, 0);
  }

  std::array<int, 2> query_layers(int l, int r) const {
    const std::uint32_t *row = layers.data() + (std::size_t)l * F;
    int lo = 1, hi = F + 1;  // row[lo - 1] <= r を保つ。row[0] = l + 1 <= r。
    while (hi - lo > 1) {
      const int mid = (lo + hi) / 2;
      if (row[mid - 1] <= (std::uint32_t)r)
        lo = mid;
      else
        hi = mid;
    }
    return {occ.ids[row[lo - 1] - 1], lo};
  }

  std::array<int, 2> query_tables(int l, int r) {
    const int p = (l / s) * s, p2 = (r / s) * s;
    const int *A = tables.data() + (std::size_t)(p / s) * occ.k;
    const int *B = tables.data() + (std::size_t)(p2 / s) * occ.k;
    for (int id = 0; id < occ.k; ++id) counts[id] = B[id] - A[id];
    for (int i = p; i < l; ++i) --counts[occ.ids[i]];
    for (int i = p2; i < r; ++i) ++counts[occ.ids[i]];
    int best = -1, best_cnt = 0;
    for (int id = 0; id < occ.k; ++id)
      if (counts[id] > best_cnt) best_cnt = counts[id], best = id;
    return {best, best_cnt};
  }

  std::array<int, 2> query(int l, int r) {
    const std::array<int, 2> got = layered ? query_layers(l, r) : query_tables(l, r);
    return {occ.key[got[0]], got[1]};
  }
};
