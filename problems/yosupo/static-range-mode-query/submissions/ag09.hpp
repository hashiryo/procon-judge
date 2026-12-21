#pragma once
// 区間最頻値を、線形の記憶域で 1 問ずつ答えるオンラインの方式。
//
// 方式は iwiwi/algorithm-proofs の "Faster range mode queries in linear space"
// (09-Faster-range-mode-queries-in-linear-space、Apache-2.0) の有限長の分岐を写したもの。
// 論文の主定理の方式 (頻度の層、anchors、積の索引、filter) は L = 1 + floor(log2 n) が
// 巨大な定数 H 以上のときだけ使われ、実際の長さ (n <= 10^5 など) では論文自身が
// Lean の RangeMode.Concrete の有限の索引を使う (TeX の "Cutoff and initialization")。
//
// 有限の索引の形は次のとおり。L = 1 + floor(log2 n)、g = floor((L + floor(log2 L)) / 2)、
// b = L - g、s = 2^g、B = 2^b とする。位置を B おきに切った切れ目 j*B (j = 0, .., s-1) を使う。
//   - 出現位置の列: 値を座標圧縮し、位置を (値, 位置) の順に並べる。位置 p の値の番号、
//     その値の列の中での番号 (rank)、前の出現の数 (ord)、残りの出現の数 (rest) で、
//     前後の出現を O(1) に引く。
//   - palette: 値を (値, 位置) の順に並べた列の、s おきの位置の値 (h*s 番目、h = 0, .., B-1)。
//     列に s 回以上出る値は、この中に必ず 1 回以上現れる。
//   - 接頭辞の数: 各 palette の値の、切れ目 j*B より前の出現数を B*s 個 (2^L 個) 持つ。
//   - 切れ目ごとの行: 切れ目 i*B から始めて右端を j*B に広げたときの最頻値の回数の最大
//     min(s, peak(i*B, j*B)) を、j = 0, .., s の幅 s+1 の単調な行として持つ。行は
//     マークの位置 j + f(j) を 2s ビットに詰め、64 位置ごとの rank と 64 ビットのマスクで持つ。
//
// 問い [l, r) は、i = floor(l/B) + 1、j = floor(r/B) とし、内側 [i*B, j*B) をまず解く。
// palette の数 (B 個) の差の最大が内側の最頻値の下界になる。行の値 raw がその下界を超えるなら、
// raw は cap されておらず内側の最頻値そのものなので、raw に初めて届く列 k を二分探索し、
// ブロック [(k-1)*B, k*B) を後ろ向きのテスト (behind) で走査して、その回数だけ出る値を取り出す。
// 最後に両端 [l, i*B) と [j*B, r) を、出現列の番号を使う前後向きのテストで走査して伸ばす。
// 使うテストは、位置 p で回数 t のとき、A[p] の [p, r) の回数が t より大きいかを
// 出現列の (番号 + t) が範囲内で位置 < r かで見るもの (ahead) と、[l, p+1) の回数が t より
// 大きいかを (番号 - t) が範囲内で位置 >= l かで見るもの (behind)。
// どの走査も成功した回数だけ回数が増え、位置は 1 ずつ進むので、問いは O(2^b + g) 時間。
// 記憶は O(n) 語 (行は 2s ビットを 64 ビット語に詰める)。前処理は O(n * 2^g)。
//
// 論文からの簡略化: 行の記憶の表現は、論文の L ビットごとの詰め方の代わりに 64 ビット語で
// 詰める。rank の選択は二分探索 (O(g)) のまま。出現位置の列は、位置ごとに ord と rest を
// 持って、問いの中で値の先頭引きを省く。前処理の座標圧縮は 32 bit の radix sort で行う。
// 値が 1 種類の列と、全部の値が違う列だけは O(1) で答える近道を入れた。

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <vector>

#include "pj.hpp"

namespace range_mode_ag09 {

struct Index {
  int n = 0, k = 0;
  int L = 0, g = 0, b = 0;
  int s = 0, B = 0, pal = 0;
  bool constant = false, distinct = false;

  std::vector<int> dict;       // 番号 -> 元の値
  std::vector<int> ids;        // 位置 -> 番号
  std::vector<int> pos;        // 位置を (番号, 位置) の順に並べたもの
  std::vector<int> rank;       // 位置 p の pos の中での番号
  std::vector<int> ord;        // 位置 p より前に出た A[p] の回数 (その値の出現列の中での番号)
  std::vector<int> rest;       // 位置 p 以降に出た A[p] の回数
  std::vector<int> sample_id;  // palette の番号 h -> 値の番号 (-1 はダミー)
  std::vector<int> pref;       // pref[j * pal + h] = sample h の a[0, j*B) の回数

  // 行の詰め方。行 i は s + 1 列。j + f(j) の位置にマークを置き、64 位置ごとの
  // rank (その 64 位置より前のマークの数) と、64 ビットのマスクを持つ。
  int blocks = 0, nrows = 0;
  std::vector<std::uint32_t> row_rank;
  std::vector<std::uint64_t> row_chunk;

  void build(const std::vector<int> &a) {
    n = (int)a.size();
    if (n == 0) return;
    // 位置を値の小さい順 (同じ値なら位置の小さい順) に安定な radix sort で並べる。
    // 値を 32 bit の符号を反転した符号なし整数と見て、下位のバイトから 4 回。
    ids.resize(n);
    pos.resize(n);
    rank.resize(n);
    for (int i = 0; i < n; ++i) pos[i] = i;
    {
      int *src = pos.data(), *dst = rank.data();
      for (int shift = 0; shift < 32; shift += 8) {
        std::uint32_t cnt[256] = {};
        for (int i = 0; i < n; ++i) ++cnt[((std::uint32_t)a[src[i]] ^ 0x80000000u) >> shift & 255];
        std::uint32_t sum = 0;
        for (int b = 0; b < 256; ++b) {
          const std::uint32_t c = cnt[b];
          cnt[b] = sum;
          sum += c;
        }
        for (int i = 0; i < n; ++i) dst[cnt[((std::uint32_t)a[src[i]] ^ 0x80000000u) >> shift & 255]++] = src[i];
        std::swap(src, dst);
      }
    }
    dict.clear();
    std::vector<int> off;
    int id = -1, last_val = 0;
    for (int j = 0; j < n; ++j) {
      const int p = pos[j];
      const int val = a[p];
      if (j == 0 || val != last_val) {
        dict.push_back(val);
        ++id;
        off.push_back(j);
        last_val = val;
      }
      ids[p] = id;
      rank[p] = j;
    }
    off.push_back(n);
    k = id + 1;
    int max_freq = 0;
    for (int x = 0; x < k; ++x) max_freq = std::max(max_freq, off[x + 1] - off[x]);
    ord.resize(n);
    rest.resize(n);
    for (int p = 0; p < n; ++p) {
      const int x = ids[p];
      ord[p] = rank[p] - off[x];
      rest[p] = off[x + 1] - rank[p];
    }
    if (k == 1) {
      constant = true;
      return;
    }
    if (max_freq == 1) {
      distinct = true;
      return;
    }
    L = (int)std::bit_width((unsigned)n);
    g = (L + (int)std::bit_width((unsigned)L) - 1) / 2;
    b = L - g;
    s = 1 << g;
    B = 1 << b;
    pal = B;

    // palette: (値, 位置) の順の列の h*s 番目の位置の値。
    sample_id.assign(pal, -1);
    for (int h = 0; h < pal; ++h) {
      const long long idx = (long long)h * s;
      if (idx < n) sample_id[h] = ids[pos[(std::size_t)idx]];
    }

    // 切れ目 j*B より前の、palette の値の出現数。
    pref.assign((std::size_t)s * pal, 0);
    {
      std::vector<int> cnt(k, 0);
      for (int j = 1; j < s; ++j) {
        const int from = (j - 1) * B;
        const int to = (int)std::min((long long)j * B, (long long)n);
        for (int p = from; p < to; ++p) ++cnt[ids[p]];
        int *row = pref.data() + (std::size_t)j * pal;
        for (int h = 0; h < pal; ++h) {
          const int id = sample_id[h];
          row[h] = id >= 0 ? cnt[id] : 0;
        }
      }
    }

    // 行 i: f(j) = min(s, peak(i*B, j*B))、j = 0, .., s。問いは i <= floor(n / B) の行だけ使う。
    blocks = 2 * s / 64 + 1;
    nrows = std::min(s, n / B + 1);
    row_chunk.assign((std::size_t)nrows * blocks, 0);
    row_rank.resize((std::size_t)nrows * blocks);
    std::vector<int> cnt(k, 0);
    for (int i = 0; i < nrows; ++i) {
      std::uint64_t *chunks = row_chunk.data() + (std::size_t)i * blocks;
      std::fill(chunks, chunks + blocks, std::uint64_t(0));
      std::fill(cnt.begin(), cnt.end(), 0);
      auto mark = [&](int m) { chunks[m >> 6] |= std::uint64_t(1) << (m & 63); };
      // j <= i は空の区間なので f(j) = 0。
      for (int j = 0; j <= i; ++j) mark(j);
      int p = i * B, best = 0;
      for (int j = i + 1; j <= s; ++j) {
        const int end = (int)std::min((long long)j * B, (long long)n);
        while (p < end) {
          const int id = ids[p++];
          const int v = ++cnt[id];
          if (v > best) best = v;
        }
        mark(j + std::min(s, best));
      }
      int running = 0;
      for (int c = 0; c < blocks; ++c) {
        row_rank[(std::size_t)i * blocks + c] = (std::uint32_t)running;
        running += (int)std::popcount(chunks[c]);
      }
    }
  }

  // 行 i の rank(p) = j + f(j) < p となる j の数。p は 0 <= p <= 2s (呼び出し側の二分探索の範囲)。
  [[gnu::always_inline]] int row_rank_at(int i, int p) const {
    const int c = p >> 6;
    const std::size_t idx = (std::size_t)i * blocks + c;
    const int bit = p & 63;
    const std::uint64_t mask = bit ? ((std::uint64_t(1) << bit) - 1) : 0;
    return (int)row_rank[idx] + (int)std::popcount(row_chunk[idx] & mask);
  }

  // 行 i の f(j) = min(s, peak(i*B, j*B))。
  int row_value(int i, int j) const {
    // j + f(j) は [j, j + s] にある。rank(p) >= j + 1 が初めて成る p の手前が j + f(j)。
    int lo = j, hi = j + s + 1;
    while (hi - lo > 1) {
      const int mid = (lo + hi) >> 1;
      if (row_rank_at(i, mid) >= j + 1)
        hi = mid;
      else
        lo = mid;
    }
    return lo - j;
  }

  // 行 i で f(k) >= v となる最小の k (v >= 1)。問いでは i < k <= j と分かっている。
  int row_first_at_least(int i, int j, int v) const {
    // v <= p - rank(p) が初めて成る p の手前 a から、k = a + 1 - v。a は [i + v, j + v - 1]。
    int lo = i + v - 1, hi = j + v;
    while (hi - lo > 1) {
      const int mid = (lo + hi) >> 1;
      if (v <= mid - row_rank_at(i, mid))
        hi = mid;
      else
        lo = mid;
    }
    return lo + 1 - v;
  }

  std::array<int, 2> query(int l, int r) const {
    if (constant) return {dict[0], r - l};
    if (distinct) return {dict[ids[l]], 1};
    int best = -1, cnt = 0;
    int u = l, v = l;
    const int i = l / B + 1, j = r / B;
    if (i <= j) {
      u = i * B;
      v = j * B;
      const int *pi = pref.data() + (std::size_t)i * pal;
      const int *pj = pref.data() + (std::size_t)j * pal;
      for (int h = 0; h < pal; ++h) {
        const int c = pj[h] - pi[h];
        if (c > cnt) cnt = c, best = sample_id[h];
      }
      const int cap = row_value(i, j);
      if (cap > cnt) {
        // cap は cap されておらず、内側の最頻値は cap。初めて cap に届くブロックから取り出す。
        const int kk = row_first_at_least(i, j, cap);
        int t = cap - 1, bid = -1;
        const int x = (kk - 1) * B, y = kk * B;
        for (int p = x; p < y && t < cap; ++p) {
          while (t <= ord[p] && pos[rank[p] - t] >= u) {
            bid = ids[p];
            ++t;
          }
        }
        best = bid;
        cnt = t;
      }
    }
    // 左の端数 [l, u): A[p] の [p, r) の回数が今の回数より大きければ伸ばす。
    for (int p = l; p < u; ++p) {
      while (cnt < rest[p] && pos[rank[p] + cnt] < r) {
        best = ids[p];
        ++cnt;
      }
    }
    // 右の端数 [v, r): A[p] の [l, p+1) の回数が今の回数より大きければ伸ばす。
    for (int p = v; p < r; ++p) {
      while (cnt <= ord[p] && pos[rank[p] - cnt] >= l) {
        best = ids[p];
        ++cnt;
      }
    }
    return {dict[best], cnt};
  }
};

}  // namespace range_mode_ag09

struct Solver {
  range_mode_ag09::Index index;

  explicit Solver(const std::vector<int> &a) { index.build(a); }

  std::array<int, 2> query(int l, int r) const { return index.query(l, r); }
};
