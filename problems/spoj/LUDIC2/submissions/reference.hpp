#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない (提出と同じ考えで Fenwick を手書き)。
// N の残りの列での順位 c (= 残っている N 以下の数の個数) を、Ludic 数 L ごとに c -> c - ⌈c / L⌉ と減らし、L > c になった時点で
// 答え 1 + (当てた数) + c。必要な Ludic 数は N の 3.6 % ほどまでなので、次のようにふるう。
// - 最初の 8 個 (2, 3, 5, 7, 11, 13, 17, 23) を当てた残りは周期 P = 2 3 5 7 11 13 17 23 で繰り返すので、その順位だけをビット列で持つ。
// - L < 512 の間は語を順に走査して消す。150000 までは塊の個数を先頭から足して進み、それ以上は個数の Fenwick で順位を引いて大きい順に消す。
#include <algorithm>
#include <bit>

struct Solver {
  const u64 n;
  u64 ans = 0;
  Solver(u64 n) : n(n) {}

  static u32 select_bit(u64 x, u32 k) {  // x の下から k 番目 (0 始まり) の立っている bit の位置
    u32 pos = 0;
    for (u32 width = 32; width; width >>= 1) {
      const u32 c = std::popcount(x & ((1ull << width) - 1));
      if (k >= c) k -= c, x >>= width, pos += width;
    }
    return pos;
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
      while (!(bits[first / 64] >> (first % 64) & 1)) ++first;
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
      for (u64 &word : bits) {
        const u64 orig = word;
        const u64 cnt = std::popcount(orig);
        while (next < seen + cnt) word &= ~(1ull << select_bit(orig, next - seen)), next += L;
        seen += cnt;
      }
      alive -= (alive + L - 1) / L;
    }
    // 512 <= L < 150000: 512 bit の塊と、それを 8 つまとめた塊の個数を持ち、先頭から足して進む。
    // L >= 512 なので、512 bit の塊に消す順位は 1 つまでで、走査は前から順になる。
    constexpr u64 B = 512, W = B / 64, G = 8;
    const u64 groups = (bits.size() + W * G - 1) / (W * G);
    bits.resize(groups * W * G, 0);
    vector<uint16_t> sub(groups * G, 0);
    vector<int> group(groups, 0);
    for (u64 i = 0; i < bits.size(); ++i) sub[i / W] += std::popcount(bits[i]);
    for (u64 i = 0; i < sub.size(); ++i) group[i / G] += sub[i];
    // 512 bit の塊 b の中で rest 番目の bit を消す。
    auto clear_in = [&](u64 b, u64 rest) {
      u64 w = b * W;
      for (u32 cnt; rest >= (cnt = std::popcount(bits[w])); ++w) rest -= cnt;
      bits[w] &= ~(1ull << select_bit(bits[w], rest)), --sub[b];
    };
    while (alive) {
      advance();
      const u64 L = number(first);
      if (L >= 150000 || L >= alive) break;
      if (step(L)) {
        ans = 1 + k + c;
        return;
      }
      u64 seen = 0, next = 0;
      for (u64 g = first / (B * G); g < groups; ++g) {
        const u64 total_g = group[g];
        if (next < seen + total_g) {
          u64 before = seen;
          for (u64 b = g * G; next < seen + total_g; ++b) {
            const u64 cnt = sub[b];
            if (next < before + cnt) clear_in(b, next - before), --group[g], next += L;
            before += cnt;
          }
        }
        seen += total_g;
      }
      alive -= (alive + L - 1) / L;
    }
    // それ以上: まとめた塊の個数の Fenwick で順位を引き、大きい順に消す。
    vector<long long> fen(groups + 1, 0);
    for (u64 i = 1; i <= groups; ++i) {
      fen[i] += group[i - 1];
      if (i + (i & -i) <= groups) fen[i + (i & -i)] += fen[i];
    }
    u64 top = 1;
    while (top * 2 <= groups) top *= 2;
    auto remove = [&](u64 r) {
      u64 g = 0, rest = r;
      for (u64 w = top; w; w >>= 1)
        if (g + w <= groups && (u64)fen[g + w] <= rest) g += w, rest -= fen[g];
      u64 b = g * G;
      while (rest >= sub[b]) rest -= sub[b++];
      clear_in(b, rest), --alive;
      for (u64 i = g + 1; i <= groups; i += i & -i) --fen[i];
    };
    while (alive) {
      advance();
      const u64 L = number(first);
      if (L >= alive) break;
      if (step(L)) {
        ans = 1 + k + c;
        return;
      }
      for (u64 r = (alive - 1) / L * L; r; r -= L) remove(r);
      remove(0);
    }
    // 残りはすべて Ludic 数。
    for (u64 i = first; i < total; ++i)
      if (bits[i / 64] >> (i % 64) & 1)
        if (step(number(i))) break;
    ans = 1 + k + c;
  }

  u64 answer() const { return ans; }
};
