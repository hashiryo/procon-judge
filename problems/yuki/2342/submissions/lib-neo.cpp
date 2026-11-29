// 双対の verify。木と剰余と (位置, 深さ) の点への 1 次関数の作用を、すべて NeoLibrary で書いたもの。
// 作用と点の取得は neo/base/ds/kd/KdDual.hpp (1 点 1 ノードの kd 木) で持つ。
#include <iostream>
#include <array>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/kd/KdDual.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
using namespace std;
using Mint= ZMod<998244353>;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, Q;
 cin >> N >> Q;
 vector<array<int, 2>> es(N - 1);
 for(auto& e: es) cin >> e[0] >> e[1], --e[0], --e[1];
 HeavyLightDecomposition tree(N, es, 0);
 vector<array<int, 2>> pt(N);
 vector<unsigned> init(N);
 for(int v= 0; v < N; ++v) {
  long long X;
  cin >> X;
  pt[v]= {tree.to_seq(v), tree.depth(v)};
  init[v]= Mint(X).val();
 }
 KdDual<KdRingMod998, 2> kd(pt, init);
 while(Q--) {
  int t;
  cin >> t;
  if(t == 1) {
   int V;
   cin >> V, --V;
   cout << kd.get(V) << "\n";
  } else if(t == 2) {
   int V, K, C, D;
   cin >> V >> K >> C >> D, --V;
   const unsigned ca= Mint(C).val(), da= Mint(D).val();
   for(int i= 0; i <= K; ++i) {
    const int p= tree.parent(V);
    auto [l, r]= tree.subtree(V);
    const int d= tree.depth(V);
    if(p == -1) {
     kd.apply({l, d}, {r, d + K - i + 1}, ca, da);
     break;
    }
    kd.apply({l, d + K - i - 1}, {r, d + K - i + 1}, ca, da);
    V= p;
   }
  } else if(t == 3) {
   int V, C, D;
   cin >> V >> C >> D, --V;
   auto [l, r]= tree.subtree(V);
   kd.apply({l, 0}, {r, N + 1}, Mint(C).val(), Mint(D).val());
  } else {
   int U, V, C, D;
   cin >> U >> V >> C >> D, --U, --V;
   const unsigned ca= Mint(C).val(), da= Mint(D).val();
   tree.path(U, V, [&](int a, int b) {
    if(a > b) swap(a, b);
    kd.apply({a, 0}, {b + 1, N + 1}, ca, da);
   });
  }
 }
 return 0;
}
