#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Real= long double;
 using P= Point<Real>;
 int V, R;
 in >> V >> R;
 vector<P> ps(V);
 map<P, int> id;
 for(int i= 0; i < V; ++i) in >> ps[i], id[ps[i]]= i;
 UnionFind uf(V);
 Real ans= 0;
 for(const auto& e: Convex(ps).edges()) uf.unite(id[e.p], id[e.q]), ans+= e.length();
 vector<Segment<Real>> ss;
 for(int i= 0; i < R; ++i) {
  int s, t;
  in >> s >> t;
  if(!uf.same(--s, --t)) ss.emplace_back(ps[s], ps[t]);
 }
 sort(ss.begin(), ss.end(), [](const auto& a, const auto& b) { return a.length() < b.length(); });
 for(const auto& e: ss)
  if(!uf.same(id[e.p], id[e.q])) uf.unite(id[e.p], id[e.q]), ans+= e.length();
 out.fixed(12), out <<ans << '\n';
 return 0;
}
