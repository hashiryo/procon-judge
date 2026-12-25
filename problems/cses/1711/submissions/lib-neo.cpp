// NeoLibrary の MaxFlow (neo/algo/optimize/flow/MaxFlow.hpp) で解く。転送装置を容量 1 の辺にして flow(1, n) で流し、decompose(1, n) が
// 返す道 (辺の番号の列) をそのまま部屋の列に直して出す。容量が 1 なので、どの道の流量も 1 になる。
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
 MaxFlow<int> g(n + 1);
 std::vector<std::array<int, 2>> es(m);
 for(auto& [a, b]: es) {
  in >> a >> b;
  g.add_edge(a, b, 1);
 }
 const int k= g.flow(1, n);
 out << k << '\n';
 for(auto& [d, path]: g.decompose(1, n))
  for(int rep= 0; rep < d; ++rep) {
   out << (int)path.size() + 1 << "\n1";
   for(int e: path) out << ' ' << es[e][1];
   out << '\n';
  }
}
