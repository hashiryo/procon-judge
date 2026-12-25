// ポテンシャルUF
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, Q;
 in >> N >> Q;
 PotentializedUnionFind<long long> uf(N);
 vector<int> S;
 for(int i= 0; i < Q; ++i) {
  int a, b, d;
  in >> a >> b >> d, --a, --b;
  if(uf.unite(a, b, d) != 2) S.push_back(i + 1);
 }
 for(int i= 0, m= S.size(); i < m; ++i) out << (i ? " " : "") << S[i];
 out << '\n';
 return 0;
}
