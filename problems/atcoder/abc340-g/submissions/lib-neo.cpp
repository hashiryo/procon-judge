// ABC340 G (Leaf Color) を、NeoLibrary の骨格 Tree、O(1) の LCA、補助木 AuxiliaryTree で解く。
// 色 c の頂点の集合 S_c ごとに補助木を作り、位置の大きい方から (子が先に) DP する。
// 補助木の頂点 v で、g[v] を子の枝の選び方の積、s[v] を「ちょうど 1 本の枝を取る」選び方の和とすると、
// 上端が v の集合の数は、v が色 c なら g[v] - 1、そうでなければ g[v] - 1 - s[v]。
// 頂点は骨格の位置の順に色へ配るので、補助木は整列済みの入力を O(k) で組む口 (build_presorted) に渡せる。
// 1 頂点の集合は別に N 通り。O(N log N) のうち、並べ替えは骨格の構築だけで済む。
#include "pj.hpp"

#include <array>
#include <span>
#include <vector>

#include "neo/base/ds/tree/AuxiliaryTree.hpp"
#include "neo/base/ds/tree/LCA.hpp"
#include "neo/base/ds/tree/Tree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;

static constexpr unsigned MOD = 998244353;

int main() {
  int n;
  in >> n;
  std::vector<int> a(n);
  for (auto &x : a) in >> x;
  std::vector<std::array<int, 2>> es(std::size_t(n > 0 ? n - 1 : 0));
  for (auto &e : es) in >> e[0] >> e[1], --e[0], --e[1];
  Tree t(n, es);
  LCA lca(t);
  AuxiliaryTree at(t, lca);
  // 色ごとに頂点を骨格の位置の順に並べる (数えてから詰める)。
  std::vector<int> start(std::size_t(n) + 2, 0);
  for (int v = 0; v < n; ++v) ++start[std::size_t(a[std::size_t(v)]) + 1];
  for (int c = 0; c <= n; ++c) start[std::size_t(c) + 1]+= start[std::size_t(c)];
  std::vector<int> bycol(std::size_t(n), 0);
  std::vector<int> fill(start.begin(), start.end() - 1);
  for (int i = 0; i < n; ++i) {
    const int v= t.to_vertex(i);
    bycol[std::size_t(fill[std::size_t(a[std::size_t(v)])]++)]= v;
  }
  // 補助木ごとの DP。g と s は次の色に使い回す。
  std::vector<unsigned> g, s;
  unsigned long long ans= n;  // 1 頂点の集合
  for (int c= 1; c <= n; ++c) {
    const int lo= start[std::size_t(c)], hi= start[std::size_t(c) + 1];
    if(hi - lo < 2) continue;
    auto r= at.build_presorted(std::span<const int>(bycol.data() + lo, std::size_t(hi - lo)));
    const int sz= int(r.size());
    g.assign(std::size_t(sz), 1), s.assign(std::size_t(sz), 0);
    for(int i= sz - 1; i >= 0; --i) {
      const unsigned gi= g[std::size_t(i)], si= s[std::size_t(i)];
      const unsigned marked= a[std::size_t(r.vertices[std::size_t(i)])] == c ? 1u : 0u;
      unsigned contrib= gi + MOD - 1;  // 枝が 2 本以上
      if(!marked) contrib+= MOD - si;  // 1 本だけなら上端も葉になるので除く
      ans+= contrib % MOD;
      if(r.parent[std::size_t(i)] >= 0) {
        const int p= r.parent[std::size_t(i)];
        const unsigned f= (gi + marked) % MOD;  // 枝を取り、上端に付ける
        g[std::size_t(p)]= unsigned((unsigned long long)g[std::size_t(p)] * f % MOD);
        unsigned t2= s[std::size_t(p)] + f;
        if(t2 >= MOD) t2-= MOD;
        t2+= MOD - 1;
        if(t2 >= MOD) t2-= MOD;
        s[std::size_t(p)]= t2;
      }
    }
  }
  out << unsigned(ans % MOD) << '\n';
  return 0;
}
