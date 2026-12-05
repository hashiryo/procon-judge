// NeoLibrary の matrix_tree (行列木定理、neo/algo/count/graph/matrix_tree.hpp) で全域木の数を求める。
// 中では入力の辺の列からラプラシアンを作り、頂点 0 の行と列を除いた行列式を det で求める。
#include <cstdio>
#include <utility>
#include <vector>
#include "neo/algo/count/graph/matrix_tree.hpp"
int main() {
 using Z= ZMod<998244353>;
 int N, M;
 if(scanf("%d %d", &N, &M) != 2) return 1;
 std::vector<std::pair<int, int>> es(M);
 for(auto& [u, v]: es)
  if(scanf("%d %d", &u, &v) != 2) return 1;
 printf("%u\n", matrix_tree<Z>(N, es).val());
 return 0;
}
