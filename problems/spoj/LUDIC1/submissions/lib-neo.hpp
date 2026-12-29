#pragma once
// Ludic 数を M = min(max N, 5 * 10^7) まで作る。L が小さい間は残りの列を詰め直し、そのあとはビット列と塊ごとの個数の Fenwick で
// 順位 0, L, 2L, ... の要素を大きい順に消す。残りが L 個以下になったら、残りはすべて Ludic 数。
// N > M の問いは、残りの列での N の順位 c を、Ludic 数 L ごとに c -> c - ⌈c / L⌉ と減らし、L > c になったら残り c 個を足す。
#include <algorithm>
#include <bit>
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "neo/base/ds/range/Fenwick.hpp"

struct Solver {
  const vector<u32> &ns;
  vector<u32> ans;
  Solver(const vector<u32> &ns) : ns(ns) {}

  static vector<u32> ludics(u32 M) {
    vector<u32> res, a;
    if (M >= 2) res.push_back(2);
    a.reserve(M / 2);
    for (u32 x = 3; x <= M; x += 2) a.push_back(x);
    while (!a.empty() && a[0] < 512 && a[0] < a.size()) {
      const u32 L = a[0];
      res.push_back(L);
      size_t w = 0;
      for (size_t r = 0; r < a.size(); r += L)
        for (size_t i = r + 1, e = min(r + L, a.size()); i < e; ++i) a[w++] = a[i];
      a.resize(w);
    }
    constexpr u32 B = 512, W = B / 64;
    const u32 n = a.size(), blocks = (n + B - 1) / B;
    vector<u64> bits(blocks * W, 0);
    for (u32 i = 0; i < n; ++i) bits[i / 64] |= 1ull << (i % 64);
    vector<int> cnt(blocks, B);
    if (blocks) cnt.back() = n - (blocks - 1) * B;
    Fenwick<monoid::Sum<int>> fen(cnt);
    u32 alive = n, first = 0;
    auto remove = [&](u32 i) { bits[i / 64] &= ~(1ull << (i % 64)), fen.add(i / B, -1), --alive; };
    auto select = [&](u32 r) {
      const int b = fen.max_right([&](int s) { return s <= (int)r; });
      u32 k = r - fen.prod(b);
      for (u32 w = b * W;; ++w) {
        const u32 c = std::popcount(bits[w]);
        if (k < c) {
          u64 x = bits[w];
          while (k--) x &= x - 1;
          return u32(w * 64 + std::countr_zero(x));
        }
        k -= c;
      }
    };
    while (alive) {
      while (!(bits[first / 64] >> (first % 64) & 1)) ++first;
      const u32 L = a[first];
      if (L >= alive) break;
      res.push_back(L);
      for (u32 r = (alive - 1) / L * L; r; r -= L) remove(select(r));
      remove(first);
    }
    for (u32 i = first; i < n; ++i)
      if (bits[i / 64] >> (i % 64) & 1) res.push_back(a[i]);
    return res;
  }

  void run() {
    const u32 maxn = ns.empty() ? 1 : *max_element(ns.begin(), ns.end());
    const u32 M = min<u32>(maxn, 50000000);
    const vector<u32> L = ludics(M);
    // N の小さい順に並べ、M を超える問いは Ludic 数を順に当てて一斉に進める。
    vector<u32> order(ns.size()), c(ns.size()), res(ns.size());
    for (u32 i = 0; i < ns.size(); ++i) order[i] = i;
    sort(order.begin(), order.end(), [&](u32 x, u32 y) { return ns[x] < ns[y]; });
    size_t head = 0;
    while (head < order.size() && ns[order[head]] <= M) {
      const u32 i = order[head++];
      res[i] = upper_bound(L.begin(), L.end(), ns[i]) - L.begin() + 1;
    }
    vector<u32> rank;
    for (size_t k = head; k < order.size(); ++k) rank.push_back(ns[order[k]] - 1);
    size_t done = 0;
    for (size_t s = 0; done < rank.size(); ++s) {
      const u32 l = L[s];
      while (done < rank.size() && l > rank[done]) res[order[head + done]] = 1 + s + rank[done], ++done;
      const u64 inv = ~u64(0) / l + 1;
      for (size_t k = done; k < rank.size(); ++k) rank[k] -= u32((unsigned __int128)inv * (rank[k] + l - 1) >> 64);
    }
    ans = res;
  }

  const vector<u32> &answer() const { return ans; }
};
