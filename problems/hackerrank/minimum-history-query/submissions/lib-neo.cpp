// 永続化 の verify

#include <iostream>
#include <vector>
#include "neo/base/ds/range/PersistentSegmentTree.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N);
 for(int i= 0; i < N; i++) in >> A[i];
 int Q1;
 in >> Q1;
 using Seg= PersistentSegmentTree<monoid::Min<int>>;
 vector<Seg> seg(Q1 + 1);
 seg[0]= Seg(A);
 for(int i= 1; i <= Q1; i++) {
  int p, x;
  in >> p >> x;
  seg[i]= seg[i - 1].set(--p, x);
 }
 int Q2;
 in >> Q2;
 int X= 0;
 for(int i= 0; i < Q2; i++) {
  int a, b, c;
  in >> a >> b >> c;
  int k= X ^ a, l= b ^ X, r= c ^ X;
  out << (X= seg[k].prod(--l, r)) << '\n';
 }
 return 0;
}
