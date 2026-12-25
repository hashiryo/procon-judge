// https://atcoder.jp/contests/abc331/tasks/abc331_f
// 1 文字の書き換えと部分文字列の回文判定。
// 前向きと後ろ向きの多項式ハッシュを SegmentTree に載せ、範囲 [L, R) の前半 [L, L + len/2) の前向きのハッシュと、後半 [R - len/2, R) の後ろ向きのハッシュを比べる。
// モノイドは、法 2^61 - 1 の剰余を遅らせた版 (problems/_shared/hashlazy/PolyHash61Lazy.hpp) で、基数は RollingHashLazy と同じ乱択の値。
// 写し元の lib-neo.cpp から include と型の名前だけを替えたもの。
#include <iostream>
#include <string>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "_shared/hashlazy/PolyHash61Lazy.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 int n, q;
 scanner >> n >> q;
 string s;
 scanner >> s;
 SegmentTree<monoid::PolyHash61Lazy> seg(n, [&](int i) { return monoid::PolyHash61Lazy::from_char(s[i]); });
 string out;
 out.reserve(q * 4);
 for(int i= 0; i < q; ++i) {
  int t;
  scanner >> t;
  if(t == 1) {
   int x;
   char c;
   scanner >> x >> c;
   seg.set(x - 1, monoid::PolyHash61Lazy::from_char(c));
  } else {
   int l, r;
   scanner >> l >> r;
   const int L= l - 1, R= r, half= (R - L) / 2;
   out+= seg.prod(L, L + half).h == seg.prod(R - half, R).hr ? "Yes\n" : "No\n";
  }
 }
 fwrite(out.data(), 1, out.size(), stdout);
}
