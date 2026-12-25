// max_right
#include <iostream>
#include <vector>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 vector<int> A(N), B(M);
 for(int i= 0; i < N; ++i) in >> A[i];
 for(int i= 0; i < M; ++i) in >> B[i];
 SegmentTree<monoid::Max<int>> seg(B);
 for(int i= 0; i < N; ++i) {
  int j= seg.max_right(0, [&](int x) { return x < A[i]; });
  if(j == M) return out << "No\n" << i + 1 << '\n', 0;
  seg.set(j, seg[j] - A[i]);
 }
 out << "Yes\n";
 for(int i= 0; i < M; ++i) out << B[i] - seg[i] << " \n"[i + 1 == M];
 return 0;
}
