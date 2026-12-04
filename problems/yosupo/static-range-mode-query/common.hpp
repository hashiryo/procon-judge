#pragma once
// 区間最頻値の平方分割の共通の核。
//
// 前処理は 2 つ。値ごとの出現位置の列 (CSR) と、各位置がその列の中で何番目かの rank を作る。
// ブロックの組 [bi, bj] の最頻値とその回数を、ブロックの幅 s ごとに三角の表に持つ。表は
// (n/s)^2 / 2 個で、s = sqrt(n) なら n 個ほどになる。
//
// クエリ [l, r) は、完全に含まれるブロックの組 (span) の最頻値から始め、span の外の端数を
// 1 つずつ見る。端数の要素 x については、x の (今の回数 + 1) 番目の出現が r より手前かを
// rank で O(1) に判定し、手前なら回数を伸ばす。伸ばすほど回数が増えるので、端数 2s 個の
// 走査と回数の伸びを合わせて O(s + 伸び) = O(s) になる (Chan らの方法の、表を三角に持つ形)。
//
// 参考文献: S. Durocher, J. Morrison, "Linear-Space Data Structures for Range Mode Query in
// Arrays", arXiv:1101.4068 (2011) の 3 節。noshi91 の「Range Mode Query 空間 Θ(n) 構築 Θ(n√n)
// クエリ Θ(√n)」の記事も同じ形。
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include "pj.hpp"

namespace range_mode_impl {

// 座標圧縮と、値ごとの出現位置の列。
struct Occurrence {
  int n = 0, k = 0;
  std::vector<int> ids;   // 各位置の、圧縮した値 (0 以上 k 未満)
  std::vector<int> key;   // 圧縮した値 -> 元の値
  std::vector<int> off;   // 値 id の出現位置は pos[off[id]], ..., pos[off[id + 1] - 1]
  std::vector<int> pos;   // 位置の昇順
  std::vector<int> rank;  // 位置 i の、pos の中での番号 (値 ids[i] の出現列の off[ids[i]] から数える)

  explicit Occurrence(const std::vector<int> &a) : n((int)a.size()) {
    key = a;
    std::sort(key.begin(), key.end());
    key.erase(std::unique(key.begin(), key.end()), key.end());
    k = (int)key.size();
    ids.resize(n);
    for (int i = 0; i < n; ++i) ids[i] = (int)(std::lower_bound(key.begin(), key.end(), a[i]) - key.begin());
    off.assign(k + 1, 0);
    for (int i = 0; i < n; ++i) ++off[ids[i] + 1];
    for (int id = 0; id < k; ++id) off[id + 1] += off[id];
    pos.resize(n);
    rank.resize(n);
    std::vector<int> fill(off.begin(), off.end() - 1);
    for (int i = 0; i < n; ++i) {
      const int id = ids[i];
      rank[i] = fill[id];
      pos[fill[id]++] = i;
    }
  }

  // 値 id の出現数を [l, r) で数える。
  int freq(int id, int l, int r) const {
    return (int)(std::lower_bound(pos.begin() + off[id], pos.begin() + off[id + 1], r) -
                 std::lower_bound(pos.begin() + off[id], pos.begin() + off[id + 1], l));
  }
};

// ブロックの組ごとの最頻値と頻度。bi <= bj の組を、bi ごとの三角に並べる。
struct BlockTable {
  int s = 1, t = 0;
  std::vector<int> row;   // row[bi] は bi の行の先頭
  std::vector<int> mode;  // 組 [bi, bj] の最頻値の id
  std::vector<int> cnt;   // 組 [bi, bj] の最頻値の回数

  BlockTable(const Occurrence &occ, int block_size) : s(std::max(1, block_size)), t((occ.n + s - 1) / s) {
    row.resize(t);
    const std::size_t total = (std::size_t)t * (t + 1) / 2;
    mode.resize(total);
    cnt.resize(total);
    std::vector<int> c(occ.k, 0);
    for (int bi = 0; bi < t; ++bi) {
      row[bi] = bi * t - bi * (bi - 1) / 2;
      int best = 0, best_id = -1;
      for (int bj = bi; bj < t; ++bj) {
        const int end = std::min(occ.n, (bj + 1) * s);
        for (int i = bj * s; i < end; ++i) {
          const int id = occ.ids[i];
          const int v = ++c[id];
          if (v > best) best = v, best_id = id;
        }
        mode[row[bi] + (bj - bi)] = best_id;
        cnt[row[bi] + (bj - bi)] = best;
      }
      // 触った値だけを 0 に戻す。
      for (int i = bi * s; i < occ.n; ++i) c[occ.ids[i]] = 0;
    }
  }

  // [bi, bj] の組 (bi > bj なら空) の最頻値の id。空なら -1。
  int span_mode(int bi, int bj) const { return bi <= bj ? mode[row[bi] + (bj - bi)] : -1; }
  int span_cnt(int bi, int bj) const { return bi <= bj ? cnt[row[bi] + (bj - bi)] : 0; }
};

// [l, r) の最頻値の id と回数。0 <= l < r <= n。
inline std::array<int, 2> query(const Occurrence &occ, const BlockTable &table, int l, int r) {
  const int s = table.s;
  const int bi = (l + s - 1) / s;  // 最初の完全なブロック
  const int bj = r / s - 1;        // 最後の完全なブロック
  int best = table.span_mode(bi, bj);
  int best_cnt = table.span_cnt(bi, bj);
  const int span_l = bi * s, span_r = std::max((bj + 1) * s, 0);
  // 前の端数。要素 x の (best_cnt + 1) 番目の出現が r より手前なら、回数を伸ばす。
  for (int i = l; i < std::min(span_l, r); ++i) {
    const int id = occ.ids[i], rk = occ.rank[i], end = occ.off[id + 1];
    if (rk + best_cnt < end && occ.pos[rk + best_cnt] < r) {
      int v = best_cnt;
      do {
        ++v;
      } while (rk + v < end && occ.pos[rk + v] < r);
      best = id, best_cnt = v;
      if (best_cnt >= (r - l + 1) / 2) return {best, best_cnt};
    }
  }
  // 後ろの端数。要素 x の (best_cnt + 1) 番前に遡った出現が l 以上なら、回数を伸ばす。
  for (int i = r; i-- > std::max(span_r, l);) {
    const int id = occ.ids[i], rk = occ.rank[i], end = occ.off[id];
    if (best_cnt <= rk - end && occ.pos[rk - best_cnt] >= l) {
      int v = best_cnt;
      do {
        ++v;
      } while (v <= rk - end && occ.pos[rk - v] >= l);
      best = id, best_cnt = v;
      if (best_cnt >= (r - l + 1) / 2) return {best, best_cnt};
    }
  }
  return {best, best_cnt};
}

}  // namespace range_mode_impl
