// NeoLibrary の bipartite_coloring (neo/algo/decide/graph/bipartite_coloring.hpp) で解く。X_{A_i} ≠ X_{B_i} を満たす 0 と 1 の列があるのは、
// 辺 (A_i, B_i) のグラフが二部グラフのとき (A_i = B_i の自己ループがあれば二部でない)。
#include <array>
#include <cstdio>
#include <vector>
#include "neo/algo/decide/graph/bipartite_coloring.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;
int main() {
 int n, m;
 in >> n >> m;
 std::vector<std::array<int, 2>> es(m);
 for(auto& e: es)
  in >> e[0];
 for(auto& e: es)
  in >> e[1];
 for(auto& e: es) --e[0], --e[1];
 out << (bipartite_coloring(n, es).empty() ? "No" : "Yes") << '\n';
}
