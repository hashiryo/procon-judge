// NeoLibrary の gomory_hu (neo/algo/optimize/flow/gomory_hu.hpp) で Gomory-Hu 木を作り、common.hpp で木の最小の
// 辺で切りながら順列を組む。
#include <vector>
#include "common.hpp"
#include "neo/algo/optimize/flow/gomory_hu.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
int main() {
 CF343E p;
 if(!p.read()) return 1;
 EdgeList es(p.n);
 std::vector<int> w;
 for(auto& [a, b, c]: p.e) es.add_edge(a, b), w.push_back(c);
 auto g= gomory_hu(p.n, es.es, w);
 p.print(g.parent, std::vector<long long>(g.weight.begin(), g.weight.end()));
}
