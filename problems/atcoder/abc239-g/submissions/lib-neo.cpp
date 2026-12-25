// NeoLibrary の MaxFlow (neo/algo/optimize/flow/MaxFlow.hpp) で解く。頂点を入口と出口に分けるのは lib-maxflow と同じで、min_cut(s) で
// s から届く頂点を見て、入口に届いて出口に届かない頂点に壁を置く。
#include <array>
#include <cstdio>
#include <vector>
#include "neo/algo/optimize/flow/MaxFlow.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;
int main() {
 int n, m;
 in >> n >> m;
 std::vector<std::array<int, 2>> es(m);
 for(auto& [a, b]: es)
  in >> a >> b;
 std::vector<long long> c(n + 1);
 for(int i= 1; i <= n; ++i)
  in >> c[i];
 const long long INF= 1LL << 60;
 MaxFlow<long long> g(2 * n + 1);
 for(int v= 1; v <= n; ++v) g.add_edge(v, v + n, v == 1 || v == n ? INF : c[v]);
 for(auto [a, b]: es) g.add_edge(a + n, b, INF), g.add_edge(b + n, a, INF);
 const long long C= g.flow(1 + n, n);
 const auto cut= g.min_cut(1 + n);
 std::vector<int> wall;
 for(int v= 2; v < n; ++v)
  if(cut[v] && !cut[v + n]) wall.push_back(v);
 out << C << '\n' << (int)wall.size() << '\n';
 for(size_t i= 0; i < wall.size(); ++i) out << wall[i] << char(i + 1 == wall.size() ? '\n' : ' ');
 if(wall.empty()) out << '\n';
}
