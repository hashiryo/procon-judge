// ロリハをセグ木で表現

#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include "neo/base/core/algebra/Pointwise.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/util/rng.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using Mint= ZMod<int(1e9) + 7>;
using K= Pointwise<Mint, Mint>;
K bs, iv;
K pw[200010];
void init(int n) {
 bs= K(Mint(rng()), Mint(rng()));
 iv= K(1) / (bs - 1);
 pw[0]= 1;
 for(int i= 1; i <= n; ++i) pw[i]= pw[i - 1] * bs;
}
struct M {
 struct T {
  K val;
  int sz;
 };
 using E= char;
 static T ti() { return {Mint(), 0}; }
 static T op(const T& l, const T& r) { return {l.val * pw[r.sz] + r.val, l.sz + r.sz}; }
 static void mp(T& v, E c) { v.val= (pw[v.sz] - 1) * iv * K(c); }
 static void cp(E& f, E g) { f= g; }
};
signed main() {
 int N;
 in >> N;
 init(N);
 string U;
 in >> U;
 vector<M::T> A(N);
 for(int i= 0; i < N; ++i) A[i]= {K(U[i]), 1};
 SegmentTree<M> seg(A);
 int Q;
 in >> Q;
 while(Q--) {
  string op;
  in >> op;
  if(op == "set") {
   int x, y;
   char z;
   in >> x >> y >> z, --x;
   seg.apply(x, y, z);
  } else {
   int a, b, c, d;
   in >> a >> b >> c >> d, --a, --c;
   int s= b - a, t= d - c, m= min(s, t);
   int ok= 0, ng= m + 1;
   while(ng - ok > 1) {
    int x= (ok + ng) / 2;
    if(seg.prod(a, a + x).val == seg.prod(c, c + x).val) ok= x;
    else ng= x;
   }
   if(ok == m) {
    out << (s < t ? "s" : s > t ? "t" : "e") << '\n';
   } else {
    K sck= seg[a + ok].val, tck= seg[c + ok].val;
    char sc= std::get<0>(sck).val(), tc= std::get<0>(tck).val();
    out << (sc < tc ? "s" : "t") << '\n';
   }
  }
 }
 return 0;
}
