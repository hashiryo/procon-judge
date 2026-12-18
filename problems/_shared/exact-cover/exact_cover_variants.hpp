#pragma once
// exact cover (Knuth の Algorithm X) の書き比べ用の写し。
//
//   exact_cover_dlx:      dancing links。節点を配列の添字で持ち、左右上下のリンクを付け替える。
//   exact_cover_bitmask:  列と行をビット列で持つ Algorithm X。列ごとの行のビット列と、行ごとの列の
//                         ビット列と、行ごとの衝突する行のビット列を持ち、残っている行をビット列で
//                         1 語ずつ落としていく。
//
// どちらも口は同じ。
//   template <class F>
//   void exact_cover(int primary, int secondary, const std::vector<std::vector<int>>& rows, const F& out);
// 列は [0, primary) が主の列 (ちょうど 1 回覆う)、[primary, primary + secondary) が従の列 (高々 1 回覆う)。
// rows[i] は行 i が覆う列の番号の列 (重複なし)。見つけた被覆ごとに、選んだ行の番号を selected に
// 入れて out(selected) を呼ぶ。out が bool を返す型なら、false を返した時点で探索を止める。
// 主の列を 1 つも覆わない行 (空の行、従の列だけを覆う行) は選ばない。
// 手元 (Apple M2 Max、nice -n 19、load average 16.9 / 15.6 / 12.9) の self-exact-cover (20 ケース、全部数える) の
// 合計は、素直な参照 (submissions/reference.hpp) が 920.2 ms、dancing links が 235.0 ms、ビット列の形が 82.4 ms
// だった。seed_012 (3 x 20 のペントミノ) は 351.9 ms、68.7 ms、7.1 ms。atcoder-abc345-d (20 ケース、最初の
// 被覆で止める) の合計は、素直な DFS (submissions/reference.hpp) が 25.0 ms、dancing links が 513.3 ms、
// ビット列の形が 64.0 ms だった (seed_018 の 6 x 7 の 1 x 2 が 7 枚で 21.7 ms、468.6 ms、59.6 ms)。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace ec_variants {

template <class F>
inline bool ec_emit(const F& out, std::vector<int>& sel) {
  if constexpr (std::is_same_v<std::invoke_result_t<const F&, std::vector<int>&>, bool>) {
    return !out(sel);
  } else {
    out(sel);
    return false;
  }
}

// dancing links。節点 0 が根、1..C が列の見出し (列 c の見出しは c + 1)、そのあとに各行の節点が並ぶ。
// 従の列の見出しは根の横の輪に入れず、自分自身を指す。
template <class F>
void exact_cover_dlx(int primary, int secondary, const std::vector<std::vector<int>>& rows, const F& out) {
  const int C = primary + secondary;
  assert(primary >= 0 && secondary >= 0);
  struct Node {
    int l, r, u, d, col, row;
  };
  std::vector<int> orig;
  std::size_t total = 0;
  std::vector<int> seen(C, -1);
  for (int i = 0; i < (int)rows.size(); ++i) {
    bool usable = false;
    for (int c : rows[i]) {
      assert(0 <= c && c < C);
      assert(seen[c] != i);
      seen[c] = i;
      if (c < primary) usable = true;
    }
    if (!usable) continue;
    orig.push_back(i);
    total += rows[i].size();
  }
  const int H = C + 1;
  std::vector<Node> nd(H + total);
  std::vector<int> sz(C + 1, 0);
  if (primary == 0) {
    nd[0].l = nd[0].r = 0;
  } else {
    for (int c = 0; c < primary; ++c) {
      const int h = c + 1;
      nd[h].l = c;
      nd[h].r = (c + 1 < primary) ? (c + 2) : 0;
    }
    nd[0].l = primary;
    nd[0].r = 1;
  }
  for (int h = 1; h <= C; ++h) {
    nd[h].u = nd[h].d = h;
    if (h > primary) nd[h].l = nd[h].r = h;
  }
  int ptr = H;
  for (std::size_t k = 0; k < orig.size(); ++k) {
    const auto& cols = rows[orig[k]];
    const int klen = (int)cols.size();
    for (int t = 0; t < klen; ++t) {
      const int id = ptr + t;
      const int h = cols[t] + 1;
      nd[id].col = h;
      nd[id].row = orig[k];
      nd[id].l = (t == 0) ? (ptr + klen - 1) : (id - 1);
      nd[id].r = (t + 1 == klen) ? ptr : (id + 1);
      nd[id].u = h;
      nd[id].d = nd[h].d;
      nd[nd[h].d].u = id;
      nd[h].d = id;
      ++sz[h];
    }
    ptr += klen;
  }
  auto cover = [&](int h) {
    nd[nd[h].l].r = nd[h].r;
    nd[nd[h].r].l = nd[h].l;
    for (int i = nd[h].d; i != h; i = nd[i].d) {
      for (int j = nd[i].r; j != i; j = nd[j].r) {
        nd[nd[j].u].d = nd[j].d;
        nd[nd[j].d].u = nd[j].u;
        --sz[nd[j].col];
      }
    }
  };
  auto uncover = [&](int h) {
    for (int i = nd[h].u; i != h; i = nd[i].u) {
      for (int j = nd[i].l; j != i; j = nd[j].l) {
        ++sz[nd[j].col];
        nd[nd[j].d].u = j;
        nd[nd[j].u].d = j;
      }
    }
    nd[nd[h].r].l = h;
    nd[nd[h].l].r = h;
  };
  std::vector<int> sel;
  sel.reserve(primary);
  auto dfs = [&](auto&& self) -> bool {
    if (nd[0].r == 0) return ec_emit(out, sel);
    int c = nd[0].r;
    for (int j = nd[c].r; j != 0; j = nd[j].r)
      if (sz[j] < sz[c]) c = j;
    if (sz[c] == 0) return false;
    cover(c);
    for (int r = nd[c].d; r != c; r = nd[r].d) {
      sel.push_back(nd[r].row);
      for (int j = nd[r].r; j != r; j = nd[j].r) cover(nd[j].col);
      if (self(self)) return true;
      for (int j = nd[r].l; j != r; j = nd[j].l) uncover(nd[j].col);
      sel.pop_back();
    }
    uncover(c);
    return false;
  };
  dfs(dfs);
}

// 列と行をビット列で持つ Algorithm X。使える行 (主の列を 1 つ以上覆う行) だけを行 0..R-1 に並べ替える。
// colbits[c] は列 c を覆う行のビット列、rowbits[r] は行 r が覆う列のビット列、
// conflict[r] は行 r と列を共有する行 (r 自身を含む) のビット列。
// 残っている主の列のうち、選べる行がいちばん少ない列 (MRV) で分枝し、行 r を選ぶと
// active &= ~conflict[r] と、主の列の残りのビットから行 r の覆う列を落とす。
template <class F>
void exact_cover_bitmask(int primary, int secondary, const std::vector<std::vector<int>>& rows, const F& out) {
  const int C = primary + secondary;
  assert(primary >= 0 && secondary >= 0);
  std::vector<int> orig;
  std::vector<const std::vector<int>*> urows;
  for (int i = 0; i < (int)rows.size(); ++i) {
    bool usable = false;
    for (int c : rows[i]) {
      assert(0 <= c && c < C);
      if (c < primary) usable = true;
    }
    if (usable) orig.push_back(i), urows.push_back(&rows[i]);
  }
  const int R = (int)orig.size();
  const int W = (R + 63) >> 6;
  const int CW = (C + 63) >> 6;
  const int PW = (primary + 63) >> 6;
  if (primary == 0) {
    std::vector<int> sel;
    ec_emit(out, sel);
    return;
  }
  std::vector<std::uint64_t> colbits((std::size_t)C * W, 0);
  std::vector<std::uint64_t> rowbits((std::size_t)R * CW, 0);
  for (int r = 0; r < R; ++r) {
    for (int c : *urows[r]) {
      colbits[(std::size_t)c * W + (r >> 6)] |= std::uint64_t(1) << (r & 63);
      rowbits[(std::size_t)r * CW + (c >> 6)] |= std::uint64_t(1) << (c & 63);
    }
  }
  std::vector<std::uint64_t> conflict((std::size_t)R * W, 0);
  for (int r = 0; r < R; ++r) {
    std::uint64_t* cr = conflict.data() + (std::size_t)r * W;
    for (int w = 0; w < CW; ++w) {
      std::uint64_t x = rowbits[(std::size_t)r * CW + w];
      while (x) {
        const int c = (w << 6) + __builtin_ctzll(x);
        x &= x - 1;
        const std::uint64_t* cc = colbits.data() + (std::size_t)c * W;
        for (int t = 0; t < W; ++t) cr[t] |= cc[t];
      }
    }
  }
  if (R == 0) return;
  const int maxd = std::min(primary, R) + 1;
  std::vector<std::vector<std::uint64_t>> act(maxd, std::vector<std::uint64_t>(W));
  std::vector<std::vector<std::uint64_t>> pr(maxd, std::vector<std::uint64_t>(PW));
  for (int w = 0; w < W; ++w) act[0][w] = ~std::uint64_t(0);
  if (R & 63) act[0][W - 1] = (std::uint64_t(1) << (R & 63)) - 1;
  for (int c = 0; c < primary; ++c) pr[0][c >> 6] |= std::uint64_t(1) << (c & 63);
  std::vector<int> sel;
  sel.reserve(maxd);
  auto dfs = [&](auto&& self, int depth) -> bool {
    const std::uint64_t* a = act[depth].data();
    const std::uint64_t* p = pr[depth].data();
    bool any = false;
    for (int w = 0; w < PW; ++w) any = any || p[w];
    if (!any) return ec_emit(out, sel);
    int best = -1, bestcnt = 0x7fffffff;
    for (int w = 0; w < PW; ++w) {
      std::uint64_t x = p[w];
      while (x) {
        const int c = (w << 6) + __builtin_ctzll(x);
        x &= x - 1;
        const std::uint64_t* cc = colbits.data() + (std::size_t)c * W;
        int cnt = 0;
        for (int t = 0; t < W; ++t) cnt += __builtin_popcountll(cc[t] & a[t]);
        if (cnt == 0) return false;
        if (cnt < bestcnt) {
          bestcnt = cnt, best = c;
          if (cnt == 1) goto done;
        }
      }
    }
  done:
    const std::uint64_t* cb = colbits.data() + (std::size_t)best * W;
    for (int w = 0; w < W; ++w) {
      std::uint64_t x = cb[w] & a[w];
      while (x) {
        const int r = (w << 6) + __builtin_ctzll(x);
        x &= x - 1;
        const std::uint64_t* cr = conflict.data() + (std::size_t)r * W;
        std::uint64_t* na = act[depth + 1].data();
        for (int t = 0; t < W; ++t) na[t] = a[t] & ~cr[t];
        std::uint64_t* np = pr[depth + 1].data();
        const std::uint64_t* rb = rowbits.data() + (std::size_t)r * CW;
        for (int t = 0; t < PW; ++t) np[t] = p[t] & ~rb[t];
        sel.push_back(orig[r]);
        if (self(self, depth + 1)) return true;
        sel.pop_back();
      }
    }
    return false;
  };
  dfs(dfs, 0);
}

}  // namespace ec_variants
