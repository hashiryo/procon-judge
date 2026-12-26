// NeoLibrary の PotentializedUnionFind<bool> (xor の群) で解く。辺 (u, v) を「色が違う」という制約として足し、矛盾すれば二部グラフで
// ないので 0。二部なら、頂点 u と結んでも二部のままの相手は、u と同じ連結成分で同じ色の頂点 (u を含む) 以外なので、成分と色ごとの
// 頂点の数 c について Σ c (N - c) / 2 から、もとからある辺の数 M を引く。
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
Scanner in;
Printer out;
int main() {
 int n, m;
 in >> n >> m;
 PotentializedUnionFind<bool> uf(n);
 bool ok= true;
 for(int i= 0; i < m; ++i) {
  int u, v;
  in >> u >> v;
  ok&= uf.unite(u - 1, v - 1, true) != 2;
 }
 if(!ok) return out << 0 << '\n', 0;
 std::vector<int> cnt(2 * n);
 for(int v= 0; v < n; ++v) ++cnt[2 * uf.find(v) + uf.potential(v)];
 long long ans= 0;
 for(long long c: cnt) ans+= c * (n - c);
 out << ans / 2 - m << '\n';
}
