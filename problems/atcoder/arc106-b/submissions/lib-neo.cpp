// lib.cpp の incidence_matrix_equation を NeoLibrary のものにした。口は (頂点の数, 辺の並び, b) で、
// 解が無ければ空の列を返す所も同じ。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/compute/graph/incidence_matrix_equation.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
using namespace std;
// 解無しの判定のverify
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int N, M;
 cin >> N >> M;
 vector<long long> a(N);
 for(int i= 0; i < N; i++) cin >> a[i];
 for(int i= 0, b; i < N; i++) cin >> b, a[i]-= b;
 EdgeList g(N, M);
 for(int i= 0; i < M; ++i) {
  int u, v;
  cin >> u >> v;
  g.es[i]= {--u, --v};
 }
 if(M) cout << (incidence_matrix_equation(N, g.es, a).empty() ? "No" : "Yes") << '\n';
 else cout << (all_of(begin(a), end(a), [](auto t) { return !t; }) ? "Yes" : "No") << '\n';
 return 0;
}
