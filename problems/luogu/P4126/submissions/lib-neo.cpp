// NeoLibrary の MaxFlow (neo/algo/optimize/flow/MaxFlow.hpp) で s から t へ流し、cut_kinds(s, t) で辺ごとに、どれかの
// 最小カットに入るか (1 以上) と、すべての最小カットに入るか (2) を答える。
#include <cstdio>
#include <string>
#include "neo/algo/optimize/flow/MaxFlow.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner scanner;
int main() {
 int n, m, s, t;
 scanner >> n >> m >> s >> t;
 MaxFlow<long long> g(n);
 for(int i= 0; i < m; ++i) {
  int u, v, c;
  scanner >> u >> v >> c;
  g.add_edge(u - 1, v - 1, c);
 }
 g.flow(s - 1, t - 1);
 const std::vector<int> k= g.cut_kinds(s - 1, t - 1);
 std::string out;
 for(int i= 0; i < m; ++i) out+= k[i] >= 1 ? '1' : '0', out+= ' ', out+= k[i] == 2 ? '1' : '0', out+= '\n';
 fputs(out.c_str(), stdout);
}
