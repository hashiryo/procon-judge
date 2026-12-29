#pragma once
// N の残りの列での順位 c (= 残っている N 以下の数の個数) を、Ludic 数 L ごとに c -> c - ⌈c / L⌉ と減らす。
// L > c になった時点で、答えは 1 + (当てた数) + c。
// 必要な Ludic 数は N の 3.6 % ほどまでなので、次のようにふるう。
// - 最初の 8 個 (2, 3, 5, 7, 11, 13, 17, 23) を当てた残りは周期 P = 2 3 5 7 11 13 17 23 で繰り返すので、その順位だけをビット列で持つ。
// - L < 512 の間は、語を順に走査して順位 0, L, 2L, ... を消す。
// - それより大きい L は、先頭 (L 自身) はその位置を直接消す。
//   ほかは場所を消す前の順位で全部引いて先読みしてから、まとめて消す。
//   L は 512 以上で、512 bit の塊に消す順位は 1 つまでなので、後から消しても塊の中の順位はずれない。
//   場所を引くのは、65536 までは塊の個数を先頭から足し、それ以上は個数の Fenwick を使う。
// - 消し終えたあとの残りはすべて Ludic 数で、立っている bit を順にたどって当てる。
#include <algorithm>
#include <bit>
#if defined(__x86_64__)
#include <immintrin.h>
#endif
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "neo/base/ds/range/Fenwick.hpp"

struct Solver {
  const u64 n;
  u64 ans = 0;
  Solver(u64 n) : n(n) {}

  // x の下から k 番目 (0 始まり) の立っている bit だけを残した値。k は x の popcount 未満。
  static u64 kth_bit_mask(u64 x, u32 k) {
#if defined(__x86_64__)
    return _pdep_u64(1ull << k, x);
#else
    u32 pos = 0;
    for (u32 width = 32; width; width >>= 1) {
      const u32 c = std::popcount(x & ((1ull << width) - 1));
      if (k >= c) k -= c, x >>= width, pos += width;
    }
    return 1ull << pos;
#endif
  }
  // v[0..8) の個数の並びで rest 番目がどこに入るかを分岐なしで求め、rest をその中の順位にする。
  template <class V> static u32 locate8(const V& v, u32& rest) {
    u32 pre[9];
    pre[0] = 0;
    for (u32 i = 0; i < 8; ++i) pre[i + 1] = pre[i] + v(i);
    u32 j = 0;
    for (u32 i = 1; i < 8; ++i) j += pre[i] <= rest;
    rest -= pre[j];
    return j;
  }

  void run() {
    static constexpr u32 FIRST[8] = {2, 3, 5, 7, 11, 13, 17, 23};
    u64 P = 1;
    for (const u32 L : FIRST) P *= L;
    // [2, 3P) に 8 個を順に当てて、周期の形を求める。head は P 未満の残り、res は 1 周期の残り (x mod P)。
    vector<u32> list;
    list.reserve(3 * P);
    for (u64 x = 2; x < 3 * P; ++x) list.push_back(x);
    for (const u32 L : FIRST) {
      size_t w = 0;
      for (size_t r = 0; r < list.size(); r += L)
        for (size_t i = r + 1, e = min<size_t>(r + L, list.size()); i < e; ++i) list[w++] = list[i];
      list.resize(w);
    }
    vector<u32> head, res;
    for (const u32 x : list) {
      if (x < P) head.push_back(x);
      else if (x < 2 * P) res.push_back(x - P);
    }
    vector<u32>().swap(list);
    const u64 M = min<u64>(n, n / 27 + 20000000);
    auto number = [&](u64 r) -> u64 {
      if (r < head.size()) return head[r];
      r -= head.size();
      return P + r / res.size() * P + res[r % res.size()];
    };
    // M 以下の残りの個数。
    u64 total;
    if (M < P) total = upper_bound(head.begin(), head.end(), M) - head.begin();
    else total = head.size() + (M - P) / P * res.size() + (upper_bound(res.begin(), res.end(), (M - P) % P) - res.begin());

    u64 c = n - 1, k = 0;
    auto step = [&](u64 L) {  // 当てたら false、L > c で打ち切るときは true
      if (L > c) return true;
      c -= (c + L - 1) / L, ++k;
      return false;
    };
    for (const u32 L : FIRST)
      if (step(L)) {
        ans = 1 + k + c;
        return;
      }

    vector<u64> bits((total + 63) / 64, ~0ull);
    if (total % 64) bits.back() = (1ull << (total % 64)) - 1;
    u64 alive = total, first = 0;
    auto advance = [&] {
      u64 w = bits[first / 64] >> (first % 64);
      while (!w) first = (first / 64 + 1) * 64, w = bits[first / 64];
      first += std::countr_zero(w);
    };
    // L < 512: 語を順に走査して、順位 0, L, 2L, ... を消す。
    while (alive) {
      advance();
      const u64 L = number(first);
      if (L >= 512) break;
      if (step(L)) {
        ans = 1 + k + c;
        return;
      }
      u64 seen = 0, next = 0;
      for (u64& word : bits) {
        const u64 orig = word;
        const u64 cnt = std::popcount(orig);
        while (next < seen + cnt) word ^= kth_bit_mask(orig, next - seen), next += L;
        seen += cnt;
      }
      alive -= (alive + L - 1) / L;
    }
    // それより大きい L は、順位 0 (先頭の L 自身) は位置が分かっているので直接消す。
    // ほかは「場所を引いて先読みする」と「消す」の 2 段にする。塊に消す順位は 1 つまでなので、場所は消す前の順位で引いてよい。
    constexpr u64 B = 512, W = B / 64, G = 8;
    const u64 groups = (bits.size() + W * G - 1) / (W * G);
    bits.resize(groups * W * G, 0);
    vector<uint16_t> sub(groups * G, 0);
    vector<int> group(groups, 0);
    for (u64 i = 0; i < bits.size(); ++i) sub[i / W] += std::popcount(bits[i]);
    for (u64 i = 0; i < sub.size(); ++i) group[i / G] += sub[i];
    vector<u64> pos(1024);  // 塊の番号 * 512 + 塊の中の順位
    size_t np = 0;
    // 512 bit の塊 b の中で rest 番目の bit を消す。
    auto clear_in = [&](u64 b, u32 rest) {
      u64* w = &bits[b * W];
      const u32 j = locate8([&](u32 i) { return (u32)std::popcount(w[i]); }, rest);
      w[j] ^= kth_bit_mask(w[j], rest);
      --sub[b];
    };
    auto push = [&](u64 b, u64 rest) {
      __builtin_prefetch(&bits[b * W], 1);
      if (np == pos.size()) pos.resize(2 * np);
      pos[np++] = b * B + rest;
    };
    auto pop_front = [&] {  // 先頭 (first) を消す。
      bits[first / 64] &= ~(1ull << (first % 64)), --sub[first / B];
    };
    // 512 <= L < 65536: 塊の個数を先頭から足して進む。L >= 512 なので、512 bit の塊に消す順位は 1 つまで。
    while (alive) {
      advance();
      const u64 L = number(first);
      if (L >= 65536 || L >= alive) break;
      if (step(L)) {
        ans = 1 + k + c;
        return;
      }
      u64 seen = 0, next = L;
      for (u64 g = first / (B * G); g < groups && next < alive;) {
        for (const u64 e = min(g + 64, groups); g < e; ++g) {
          const u64 total_g = group[g];
          if (next < seen + total_g) {
            u64 before = seen, b = g * G;
            do {
              while (next >= before + sub[b]) before += sub[b++];
              push(b, next - before), next += L;
            } while (next < seen + total_g);
          }
          seen += total_g;
        }
        for (size_t i = 0; i < np; ++i) clear_in(pos[i] / B, pos[i] % B), --group[pos[i] / B / G];
        np = 0;
      }
      pop_front(), --group[first / (B * G)];
      alive -= (alive + L - 1) / L;
    }
    // それ以上: まとめた塊の個数の Fenwick で順位を引く。
    Fenwick<monoid::Sum<int>> fen(group);
    while (alive) {
      advance();
      const u64 L = number(first);
      if (L >= alive) break;
      if (step(L)) {
        ans = 1 + k + c;
        return;
      }
      for (u64 r = L; r < alive; r += L) {
        int before = 0;
        const u64 g = fen.max_right([&](int s) {
          const bool ok = s <= (long long)r;
          if (ok) before = s;
          return ok;
        });
        u32 rest = r - before;
        const u64 b = g * G + locate8([&](u32 i) { return (u32)sub[g * G + i]; }, rest);
        push(b, rest);
      }
      for (size_t i = 0; i < np; ++i) clear_in(pos[i] / B, pos[i] % B), fen.add(pos[i] / B / G, -1);
      np = 0;
      pop_front(), fen.add(first / (B * G), -1);
      alive -= (alive + L - 1) / L;
    }
    // 残りはすべて Ludic 数。q = ⌈c / L⌉ は減る一方なので、割り算をせずに追う。
    u64 q = 0;
    auto take = [&](u64 L) {
      if (L > c) return true;
      if (!q) q = (c + L - 1) / L;
      while ((q - 1) * L >= c) --q;
      c -= q, ++k;
      return false;
    };
    // 残っている位置を順にたどる。head より後の位置の数は、周の頭 lo と base を進めて割り算をせずに求める。
    u64 lo = head.size(), base = P;
    auto value = [&](u64 p) -> u64 {
      if (p < head.size()) return head[p];
      while (p - lo >= res.size()) lo += res.size(), base += P;
      return base + res[p - lo];
    };
    bool done = false;
    for (u64 w = first / 64; w < bits.size() && !done; ++w)
      for (u64 x = bits[w]; x && !done; x &= x - 1) done = take(value(w * 64 + std::countr_zero(x)));
    ans = 1 + k + c;
  }

  u64 answer() const { return ans; }
};
