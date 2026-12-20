// 極大クリークの列挙 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   vector<vector<int>> solve(int n, const vector<array<int, 2>> &es);
//
// n 頂点の無向グラフの辺の並び es を受け、極大クリークをすべて返す。頂点は 0 から n-1。
// 自己ループは無視し、多重辺は 1 本として扱う。極大クリークは空でない頂点の集合で、どの 2 頂点も
// 辺で結ばれ、外のどの頂点もすべての頂点とは隣り合わないもの。返すクリークの並びと、クリークの
// 中の頂点の順はどちらも自由 (1 つに決まらない)。
// ハーネスは計測区間のあとに、返したクリークを確かめる。
//   - 空でなく、どの頂点も 0 <= v < n で、同じクリークの中に同じ頂点が 2 回無いこと。
//   - 各クリークのどの 2 頂点も辺で結ばれていること。
//   - 各クリークが極大であること (そのクリークのすべての頂点と隣り合う頂点が外に無いこと)。
//   - 同じクリーク (頂点の集合として) が 2 回出てこないこと。
// どれかが破れていたら invalid と出す。通れば、クリークの数と順に依らないハッシュ (各クリークの
// 頂点を昇順に並べて作ったハッシュの和、u64 で回り込む) を 1 行に出す。
// 1 つの入力の形は
//   n m
//   u_0 v_0
//   ...
// で、0 <= n <= 10000、0 <= m <= 100000、0 <= u_i, v_i < n。
#include "pj.hpp"
#include <algorithm>
#include <unordered_set>

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

namespace {
using u64 = unsigned long long;
u64 clique_hash(const vector<int> &sorted) {
  u64 h = 0xcbf29ce484222325ULL;
  for (int v : sorted) h = (h ^ (u64)(v + 1)) * 0x100000001b3ULL;
  return h;
}
struct VecHash {
  size_t operator()(const vector<int> &a) const {
    u64 h = 0x9e3779b97f4a7c15ULL;
    for (int x : a) h = (h ^ (u64)(x + 0x9e3779b9)) * 0xbf58476d1ce4e5b9ULL;
    return (size_t)h;
  }
};
}  // namespace

signed main() {
  FastScanner in;
  const int n = in.next_i32();
  const int m = in.next_i32();
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) es[i] = {in.next_i32(), in.next_i32()};
  if (!(0 <= n && n <= 10000 && 0 <= m && m <= 100000)) {
    fprintf(stderr, "input error: n = %d, m = %d\n", n, m);
    return 1;
  }
  // 入力の辺を確かめながら、ハーネスの検証用の隣接のビット列 (1 行 W 語の u64) を組む。
  const int W = (n + 63) >> 6;
  vector<u64> adj((size_t)n * W, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    if (!(0 <= u && u < n && 0 <= v && v < n)) {
      fprintf(stderr, "input error: edge (%d, %d) out of range\n", u, v);
      return 1;
    }
    if (u == v) continue;
    adj[(size_t)u * W + (v >> 6)] |= 1ULL << (v & 63);
    adj[(size_t)v * W + (u >> 6)] |= 1ULL << (u & 63);
  }

  auto t0 = chrono::steady_clock::now();
  vector<vector<int>> cls = solve(n, es);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  auto invalid = [&](const char *msg) {
    printf("invalid\n");
    fprintf(stderr, "invalid: %s\n", msg);
    report_metrics(ns);
    exit(0);
  };
  unordered_set<vector<int>, VecHash> seen;
  seen.reserve(cls.size() * 2 + 1);
  u64 total_hash = 0;
  vector<u64> common(W);
  vector<int> s;
  for (const auto &c : cls) {
    s = c;
    for (int v : s)
      if (!(0 <= v && v < n)) invalid("vertex out of range");
    sort(s.begin(), s.end());
    if (adjacent_find(s.begin(), s.end()) != s.end()) invalid("duplicate vertex in a clique");
    if (s.empty()) invalid("empty clique");
    // クリークであること: どの 2 頂点も辺で結ばれている。
    for (size_t i = 0; i < s.size(); ++i)
      for (size_t j = i + 1; j < s.size(); ++j) {
        const int u = s[i], v = s[j];
        if (!((adj[(size_t)u * W + (v >> 6)] >> (v & 63)) & 1ULL)) invalid("clique is not a clique");
      }
    // 極大であること: すべての頂点と隣り合う頂点が、クリークの外に無い。
    // 隣接に自分自身のビットは無いので、共通部分にはクリークの頂点は入らない。
    for (int k = 0; k < W; ++k) common[k] = adj[(size_t)s[0] * W + k];
    for (size_t i = 1; i < s.size(); ++i) {
      const u64 *row = adj.data() + (size_t)s[i] * W;
      for (int k = 0; k < W; ++k) common[k] &= row[k];
    }
    bool maximal = true;
    for (int k = 0; k < W; ++k)
      if (common[k]) maximal = false;
    if (!maximal) invalid("clique is not maximal");
    if (!seen.insert(s).second) invalid("duplicate clique");
    total_hash += clique_hash(s);
  }

  printf("%lld %llu\n", (long long)cls.size(), total_hash);
  report_metrics(ns);
  return 0;
}
