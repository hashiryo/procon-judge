// https://atcoder.jp/contests/abc256/tasks/abc256_h
// beats
#include <algorithm>
#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct Mono {
 struct T {
  long long sum, max;
 };
 static T ti() { return T(); }
 static T op(const T& vl, const T& vr) { return {vl.sum + vr.sum, max(vl.max, vr.max)}; }
 struct E {
  long long upd, div;
 };
 static bool mp(T& v, const E& f, int sz) {
  if(f.div == 0) return v.sum= (v.max= f.upd) * sz, true;
  if(v.sum != v.max * sz) return false;
  return v.sum= (v.max/= f.div) * sz, true;
 }
 static void cp(E& pre, const E& suf) {
  if(suf.div == 0) pre= suf;
  else pre.upd/= suf.div, pre.div= min(pre.div * suf.div, 1ll << 30);
 }
};
signed main() {
 int N, Q;
 in >> N >> Q;
 SegmentTree<Mono> seg(N, [](int) {
  long long a;
  in >> a;
  return Mono::T{a, a};
 });
 while(Q--) {
  int q, L, R;
  in >> q >> L >> R, L--;
  if(q == 3) out << seg.prod(L, R).sum << '\n';
  else {
   long long x;
   in >> x;
   if(q == 1) seg.apply(L, R, {0, x});
   if(q == 2) seg.apply(L, R, {x, 0});
  }
 }
 return 0;
}
