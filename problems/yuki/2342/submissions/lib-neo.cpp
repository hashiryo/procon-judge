// 双対の verify。木と剰余と (位置, 深さ) の点への 1 次関数の作用を、すべて NeoLibrary で書いたもの。
// 作用と点の取得は neo/base/ds/kd/KdTree.hpp (8 分の木、葉 16 点) で持つ。
#include <iostream>
#include <array>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/kd/KdTree.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using Mint= ZMod<998244353>;
struct Affine {
 using T= Mint;
 using E= array<Mint, 2>;
 static void mp(T& v, const E& e) { v= e[0] * v + e[1]; }
 static void cp(E& a, const E& b) { a= {b[0] * a[0], b[0] * a[1] + b[1]}; }
};
signed main() {
 int N, Q;
 in >> N >> Q;
 vector<array<int, 2>> es(N - 1);
 for(auto& e: es) in >> e[0] >> e[1], --e[0], --e[1];
 HeavyLightDecomposition tree(N, es, 0);
 vector<array<int, 2>> pt(N);
 vector<Mint> init(N);
 for(int v= 0; v < N; ++v) {
  long long X;
  in >> X;
  pt[v]= {tree.to_seq(v), tree.depth(v)};
  init[v]= Mint(X);
 }
 KdTree<int, 2, Affine> kd(pt, init);
 while(Q--) {
  int t;
  in >> t;
  if(t == 1) {
   int V;
   in >> V, --V;
   out << kd.get(V) << "\n";
  } else if(t == 2) {
   int V, K, C, D;
   in >> V >> K >> C >> D, --V;
   const Affine::E e= {Mint(C), Mint(D)};
   for(int i= 0; i <= K; ++i) {
    const int p= tree.parent(V);
    auto [l, r]= tree.subtree(V);
    const int d= tree.depth(V);
    if(p == -1) {
     kd.apply({l, d}, {r, d + K - i + 1}, e);
     break;
    }
    kd.apply({l, d + K - i - 1}, {r, d + K - i + 1}, e);
    V= p;
   }
  } else if(t == 3) {
   int V, C, D;
   in >> V >> C >> D, --V;
   auto [l, r]= tree.subtree(V);
   kd.apply({l, 0}, {r, N + 1}, {Mint(C), Mint(D)});
  } else {
   int U, V, C, D;
   in >> U >> V >> C >> D, --U, --V;
   const Affine::E e= {Mint(C), Mint(D)};
   tree.path(U, V, [&](int a, int b) {
    if(a > b) swap(a, b);
    kd.apply({a, 0}, {b + 1, N + 1}, e);
   });
  }
 }
 return 0;
}
