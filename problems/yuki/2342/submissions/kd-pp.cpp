// 双対の verify。点 (HLD の位置, 深さ) に affine の作用を積み、点の値を読む KD 木 (8 分の木、葉 16 点)
// (neo/base/ds/kd/KdTree.hpp) で解く。lib.cpp (今の Library の KDTree の双対) と書き比べる。
#include <iostream>
#include <tuple>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
#include "neo/base/ds/kd/KdTree.hpp"
using namespace std;
using Mint = ZMod<998244353>;
struct Affine {
 using T= Mint;
 using E= array<Mint, 2>;
 static void mp(T& v, const E& e) { v= e[0] * v + e[1]; }
 static void cp(E& a, const E& b) { a= {b[0] * a[0], b[0] * a[1] + b[1]}; }
};

signed main() {
  cin.tie(0);
  ios::sync_with_stdio(0);
  int N, Q;
  cin >> N >> Q;
  EdgeList g(N, N - 1);
  for (int i = 0; i < N - 1; ++i) cin >> g.es[i].u >> g.es[i].v, --g.es[i].u, --g.es[i].v;
  HeavyLightDecomposition tree(N, g.es, 0);
  vector<array<int, 2>> pt(N);
  vector<Mint> init(N);
  for (int v = 0; v < N; ++v) {
    Mint X;
    cin >> X;
    pt[v] = {tree.to_seq(v), tree.depth(v)};
    init[v] = X;
  }
  KdTree<int, 2, Affine> kd(pt, init);
  while (Q--) {
    int t;
    cin >> t;
    if (t == 1) {
      int V;
      cin >> V, --V;
      cout << kd.get(V) << '\n';
    } else if (t == 2) {
      int V, K, C, D;
      cin >> V >> K >> C >> D, --V;
      const Affine::E e = {Mint(C), Mint(D)};
      for (int i = 0; i <= K; ++i) {
        const int p = tree.parent(V);
        auto [l, r] = tree.subtree(V);
        const int d = tree.depth(V);
        if (p == -1) {
          kd.apply({l, d}, {r, d + K - i + 1}, e);
          break;
        }
        kd.apply({l, d + K - i - 1}, {r, d + K - i + 1}, e);
        V = p;
      }
    } else if (t == 3) {
      int V, C, D;
      cin >> V >> C >> D, --V;
      auto [l, r] = tree.subtree(V);
      kd.apply({l, 0}, {r, N + 1}, {Mint(C), Mint(D)});
    } else {
      int U, V, C, D;
      cin >> U >> V >> C >> D, --U, --V;
      const Affine::E e = {Mint(C), Mint(D)};
      tree.path(U, V, [&](int a, int b) {
        if (a > b) swap(a, b);
        kd.apply({a, 0}, {b + 1, N + 1}, e);
      });
    }
  }
  return 0;
}
