// NeoLibrary の BipartiteMatching (neo/algo/optimize/matching/BipartiteMatching.hpp) で書いたもの。木を bipartite_coloring で塗り分けて 2 つ目の入口に渡す。
// 頂点 v を除いても最大マッチングの大きさが変わらないのは、v を空ける最大マッチングがあるとき (vertex_kind(v) != 2)。
#include <array>
#include <cstdio>
#include <vector>
#include "neo/algo/optimize/matching/BipartiteMatching.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;
int main() {
 int n;
 in >> n;
 std::vector<std::array<int, 2>> es(n - 1);
 for(auto& [u, v]: es) {
  in >> u >> v;
  --u, --v;
 }
 BipartiteMatching bm(bipartite_coloring(n, es), es);
 int ans= 0;
 for(int v= 0; v < n; ++v) ans+= bm.vertex_kind(v) != 2;
 out << ans << '\n';
}
