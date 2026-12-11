#pragma once
// procon-judge の problems/_shared/seqbal/AvlSequence.hpp (WeightBalancedTree の釣り合いを AVL に替えたもの、葉に 1 要素、永続) に
// monoid::PolyHash61 を載せた提出。
// 葉に文字ではなくハッシュの値 (24 byte) を置く。lcp と compare は区間の積の二分探索をこのファイルに書く。
// コピー＆ペーストは split3 と merge で、切り捨ては split(m).first で行う。
#include <algorithm>
#include <string>
#include <tuple>
#include <vector>
#include "neo/base/ds/string/PolyHash61.hpp"
#include "_shared/seqbal/AvlSequence.hpp"

struct Solver {
  using M = monoid::PolyHash61;
  using T = M::T;
  using P = AvlSequence<M, false, true>;
  P s;
  int m;
  static bool less(const T &x, const T &y) { return x.h < y.h; }
  explicit Solver(const std::string &t, int mm) : m(mm) {
    // 置き場が 4M 節ほどに伸びると gc が走るので、そこで配列を作り直さないよう先に取る。
    P::reserve((std::size_t(1) << 22) + (std::size_t(1) << 16));
    std::vector<T> v(t.size());
    for(size_t i = 0; i < t.size(); ++i) v[i] = M::from_char(t[i]);
    s = P(v.begin(), v.end());
  }
  void copy_paste(int a, int b, int c) {
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    if(s.size() > m) s = s.split(m).first;
    if(P::pool_empty()) P::gc(s);
  }
  // s[a, b) と s[c, d) の最長共通接頭辞。長さを倍にして範囲を絞ってから二分探索する。
  int lcp(int a, int b, int c, int d) const {
    const int lim = std::min(b - a, d - c);
    if(lim <= 0) return 0;
    auto eq = [&](int k) { return s.prod(a, a + k) == s.prod(c, c + k); };
    if(eq(lim)) return lim;
    int ok = 0, ng = lim + 1;
    for(int k = 1; k <= lim; k *= 2) {
      if(!eq(k)) {
        ng = k;
        break;
      }
      ok = k;
    }
    while(ng - ok > 1) {
      const int mid = (ok + ng) / 2;
      (eq(mid) ? ok : ng) = mid;
    }
    return ok;
  }
  int compare(int a, int b, int c, int d) const {
    const int n1 = b - a, n2 = d - c, w = std::min(n1, n2);
    const int k = lcp(a, b, c, d);
    if(k == w) return (n1 > n2) - (n1 < n2);
    return less(s.get(a + k), s.get(c + k)) ? -1 : 1;
  }
};
