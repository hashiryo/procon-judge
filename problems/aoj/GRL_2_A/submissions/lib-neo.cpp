#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 UnionFind uf(N);
 vector<int> s(M), t(M);
 vector<long long> w(M);
 for(int i= 0; i < M; i++) in >> s[i] >> t[i] >> w[i];
 long long ans= 0;
 vector<int> ord(M);
 iota(ord.begin(), ord.end(), 0), sort(ord.begin(), ord.end(), [&](int l, int r) { return w[l] < w[r]; });
 for(int i: ord)
  if(uf.unite(s[i], t[i])) ans+= w[i];
 out << ans << '\n';
 return 0;
}
