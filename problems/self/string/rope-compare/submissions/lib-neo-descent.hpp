#pragma once
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木) に、monoid::PolyHash61 を載せた提出。
// コピー＆ペーストは split3 と merge で、部分列の大小は区間を切り出して 2 本の木を同時に降りる lcp_descent で比べる。
#include "neo/base/ds/range/segtree/PolyHash61.hpp"
#include "neo/base/ds/seq/PackedSequence.hpp"

namespace rope_compare {
// monoid::PolyHash61 の値は == を持たないので、同じハッシュかを答える same を足した薄い型を載せる。
struct Hash: monoid::PolyHash61 {
  static bool same(const T &a, const T &b) { return a.h == b.h && a.p == b.p; }
};
}  // namespace rope_compare

struct Solver {
  using P = PackedSequence<rope_compare::Hash, true, 4>;
  P s;
  int m;
  static bool less(const rope_compare::Hash::T &x, const rope_compare::Hash::T &y) { return x.h < y.h; }
  explicit Solver(const string &t, int mm) : m(mm) {
    vector<rope_compare::Hash::T> v(t.size());
    for (size_t i = 0; i < t.size(); ++i) v[i] = rope_compare::Hash::from_char(t[i]);
    s = P(v.begin(), v.end());
  }
  void copy_paste(int a, int b, int c) {
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    if (s.size() > m) s = s.split(m).first;
    if (P::pool_empty()) P::gc(s);
  }
  int compare(int a, int b, int c, int d) {
    const int k = s.lcp_descent(a, b, c, d), n1 = b - a, n2 = d - c;
    if (k == (n1 < n2 ? n1 : n2)) return (n1 > n2) - (n1 < n2);
    const int r = less(s.get(a + k), s.get(c + k)) ? -1 : 1;
    if (P::pool_empty()) P::gc(s);
    return r;
  }
};
