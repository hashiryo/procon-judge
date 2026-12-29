#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 提出と同じ考えを、手で書いた Fenwick 木と二分探索で書く。N > M の問いは 1 つずつ順位を更新する。
#include <algorithm>

struct Solver {
  const vector<u32> &ns;
  vector<u32> ans;
  Solver(const vector<u32> &ns) : ns(ns) {}

  static vector<u32> ludics(u32 M) {
    vector<u32> res, a;
    if (M >= 2) res.push_back(2);
    for (u32 x = 3; x <= M; x += 2) a.push_back(x);
    while (!a.empty() && a[0] < 256 && a[0] < a.size()) {
      const u32 L = a[0];
      res.push_back(L);
      vector<u32> next;
      next.reserve(a.size());
      for (size_t i = 0; i < a.size(); ++i)
        if (i % L) next.push_back(a[i]);
      a.swap(next);
    }
    const u32 n = a.size(), blocks = n / 64 + 1;
    vector<u64> bits(blocks, 0);
    vector<int> fen(blocks + 1, 0);
    for (u32 i = 0; i < n; ++i) bits[i / 64] |= 1ull << (i % 64);
    for (u32 b = 0; b < blocks; ++b) {
      fen[b + 1] += __builtin_popcountll(bits[b]);
      const u32 p = (b + 1) + ((b + 1) & -(b + 1));
      if (p <= blocks) fen[p] += fen[b + 1];
    }
    u32 alive = n, first = 0;
    int log = 0;
    while ((1u << (log + 1)) <= blocks) ++log;
    auto remove = [&](u32 i) {
      bits[i / 64] &= ~(1ull << (i % 64)), --alive;
      for (u32 p = i / 64 + 1; p <= blocks; p += p & -p) --fen[p];
    };
    auto select = [&](u32 r) {
      u32 pos = 0, rest = r;
      for (u32 step = 1u << log; step; step >>= 1)
        if (pos + step <= blocks && (u32)fen[pos + step] <= rest) pos += step, rest -= fen[pos];
      u64 x = bits[pos];
      while (rest--) x &= x - 1;
      return pos * 64 + __builtin_ctzll(x);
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
    const u32 M = min<u32>(*max_element(ns.begin(), ns.end()), 60000000);
    const vector<u32> L = ludics(M);
    for (const u32 n : ns) {
      if (n <= M) {
        ans.push_back(upper_bound(L.begin(), L.end(), n) - L.begin() + 1);
        continue;
      }
      u32 c = n - 1, s = 0;
      for (; L[s] <= c; ++s) c -= (c + L[s] - 1) / L[s];
      ans.push_back(1 + s + c);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
