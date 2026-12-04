#include "pj.hpp"
// Library Checker の graph/incremental_scc を、NeoLibrary の incremental_scc_times
// (neo/algo/decide/graph/incremental_scc.hpp) で解く。
// 辺ごとに、両端が同じ強連結成分に入る時刻 (辺の番号) を求め、その時刻の順に、
// 重みの和を持つ union-find で辺の両端を合併する。合併のたびに、成分をまたぐ組の
// x_u * x_v を足し、時刻ごとの和を出す。
// 写し (yosupo_403183.cpp、canard) も同じオフラインの分割統治で、併合の列から和を出す。
// 入出力は NeoLibrary の Scanner と Printer (neo/base/core/io/) で行う。
#include "neo/algo/decide/graph/incremental_scc.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

namespace {

constexpr uint32_t MOD= 998244353;

// 重み (x の値) の和を持つ union-find。合併のときに、成分をまたぐ組の積の和を total に足す。
class WeightedUnionFind {
 public:
  explicit WeightedUnionFind(int n): p_(n, -1), sum_(n, 0) {}
  void set_weight(int v, uint32_t x) { sum_[v]= x % MOD; }
  int find(int x) {
   while(p_[x] >= 0) {
    if(p_[p_[x]] < 0) return p_[x];
    x= p_[x]= p_[p_[x]];
   }
   return x;
  }
  void unite(int a, int b) {
   a= find(a), b= find(b);
   if(a == b) return;
   total_= uint32_t((total_ + uint64_t(sum_[a]) * sum_[b]) % MOD);
   if(p_[a] > p_[b]) std::swap(a, b);
   p_[a]+= p_[b], p_[b]= a;
   sum_[a]= uint32_t((uint64_t(sum_[a]) + sum_[b]) % MOD);
  }
  uint32_t total() const { return total_; }
 private:
  std::vector<int> p_;
  std::vector<uint32_t> sum_;
  uint32_t total_= 0;
};

}  // namespace

signed main() {
  Scanner in;
  Printer out;
  int n, m;
  in >> n >> m;
  std::vector<uint32_t> x(n);
  for(auto& v: x) {
   int a;
   in >> a;
   v= uint32_t(a);
  }
  std::vector<std::pair<int, int>> es(m);
  for(auto& [a, b]: es) in >> a >> b;
  const std::vector<int> t= incremental_scc_times(n, es);
  // 時刻の順に辺を並べる (counting sort)。時刻 m の辺は最後まで合併しないので入れない。
  std::vector<int> start(m + 1, 0), order(m);
  for(int i= 0; i < m; ++i)
   if(t[i] < m) ++start[t[i] + 1];
  for(int j= 0; j < m; ++j) start[j + 1]+= start[j];
  {
   std::vector<int> cur(start.begin(), start.end() - 1);
   for(int i= 0; i < m; ++i)
    if(t[i] < m) order[cur[t[i]]++]= i;
  }
  WeightedUnionFind uf(n);
  for(int v= 0; v < n; ++v) uf.set_weight(v, x[v]);
  std::vector<uint32_t> ans(m);
  for(int j= 0; j < m; ++j) {
   for(int k= start[j]; k < start[j + 1]; ++k) {
    const auto [a, b]= es[order[k]];
    uf.unite(a, b);
   }
   ans[j]= uf.total();
  }
  for(int j= 0; j < m; ++j) out << ans[j] << (j + 1 < m ? ' ' : '\n');
}
