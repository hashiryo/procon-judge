// reverse の verify
// NeoLibrary の neo/base/ds/seq/Sequence.hpp (塊の形) で書いたもの。

#include <iostream>
#include <vector>
#include <numeric>
#include "neo/base/ds/seq/Sequence.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using WBT= Sequence<int, true>;
 int H, W;
 in >> H >> W;
 vector<string> A(H);
 for(int i= 0; i < H; ++i) in >> A[i];
 WBT row, col;
 {
  vector<int> v(H);
  iota(v.begin(), v.end(), 0);
  row= WBT(v);
 }
 {
  vector<int> v(W);
  iota(v.begin(), v.end(), 0);
  col= WBT(v);
 }
 int Q;
 in >> Q;
 while(Q--) {
  int a, b;
  in >> a >> b;
  {
   auto [l, r]= row.split(a);
   l.reverse(), r.reverse();
   row= l + r;
  }
  {
   auto [l, r]= col.split(b);
   l.reverse(), r.reverse();
   col= l + r;
  }
 }
 auto row_= row.dump();
 auto col_= col.dump();
 for(int i= 0; i < H; ++i) {
  for(int j= 0; j < W; ++j) {
   out << A[row_[i]][col_[j]];
  }
  out << '\n';
 }
 return 0;
}
