// NeoLibrary の BipartiteMatching (neo/algo/optimize/matching/BipartiteMatching.hpp) で書いたもの。辺 i を除いても最大マッチングの大きさが変わらないのは、
// i がどの最大マッチングにも入るわけではないとき (edge_kind(i) != 2)。
#include <array>
#include <cstdio>
#include <string>
#include <vector>
#include "neo/algo/optimize/matching/BipartiteMatching.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner scanner;
int main() {
 int n, m, l;
 scanner >> n >> m >> l;
 std::vector<std::array<int, 2>> es(l);
 for(auto& [a, b]: es) {
  scanner >> a >> b;
  --a, --b;
 }
 BipartiteMatching bm(n, m, es);
 std::string out;
 for(int i= 0; i < l; ++i) out+= bm.edge_kind(i) == 2 ? "No\n" : "Yes\n";
 std::fputs(out.c_str(), stdout);
}
