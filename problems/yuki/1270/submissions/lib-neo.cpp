#include <iostream>
#include "neo/base/ds/range/Fenwick.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddMin.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "neo/base/engine/query/Mo.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 int N, Q;
 scanner >> N >> Q;
 vector<int> a(N);
 for(int i= 0; i < N; ++i) scanner >> a[i], --a[i];
 Fenwick<monoid::Sum<int>> bitl(N), bitr(N);
 SegmentTree<monoid::AddMin<int>> seg(N, 0);
 int sum= 0, sz= 0;
 for(auto x: a) {
  sum+= bitr.prod(N) - bitr.prod(x + 1);
  bitr.add(x, 1);
  seg.apply(x + 1, N, 1);
 }
 Mo mo;
 for(int q= 0; q < Q; ++q) {
  int l, r;
  scanner >> l >> r;
  mo.query(--l, r);
 }
 auto addl= [&](int i) {
  int x= a[i];
  sum-= (bitl.prod(N) - bitl.prod(x + 1)) + bitr.prod(x);
  bitl.add(x, -1);
  seg.apply(0, x, -1);
  ++sz;
 };
 auto addr= [&](int i) {
  int x= a[i];
  sum-= bitr.prod(x) + (bitl.prod(N) - bitl.prod(x + 1));
  bitr.add(x, -1);
  seg.apply(x + 1, N, -1);
  ++sz;
 };
 auto erasel= [&](int i) {
  int x= a[i];
  sum+= (bitl.prod(N) - bitl.prod(x + 1)) + bitr.prod(x);
  bitl.add(x, 1);
  seg.apply(0, x, 1);
  --sz;
 };
 auto eraser= [&](int i) {
  int x= a[i];
  sum+= bitr.prod(x) + (bitl.prod(N) - bitl.prod(x + 1));
  bitr.add(x, 1);
  seg.apply(x + 1, N, 1);
  --sz;
 };
 vector<int> ans(Q);
 auto out= [&](int q) { ans[q]= sum + seg.prod(0, N) * sz; };
 mo.run(addl, addr, erasel, eraser, out);
 for(auto x: ans) printer << x << '\n';
 return 0;
}
