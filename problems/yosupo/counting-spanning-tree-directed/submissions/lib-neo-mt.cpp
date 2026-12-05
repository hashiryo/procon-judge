// NeoLibrary の matrix_tree_directed_from_root (行列木定理、neo/algo/count/graph/matrix_tree.hpp) で、
// 根 r から全ての頂点に到達できる全域有向木の数を求める。中では入力の辺 u -> v から入次数のラプラシアンを作り、
// 根の行と列を除いた行列式を det で求める。
#include <cstdio>
#include <utility>
#include <vector>
#include "neo/algo/count/graph/matrix_tree.hpp"
int main() {
 using Z= ZMod<998244353>;
 int N, M, r;
 if(scanf("%d %d %d", &N, &M, &r) != 3) return 1;
 std::vector<std::pair<int, int>> es(M);
 for(auto& [u, v]: es)
  if(scanf("%d %d", &u, &v) != 2) return 1;
 printf("%u\n", matrix_tree_directed_from_root<Z>(N, es, r).val());
 return 0;
}
