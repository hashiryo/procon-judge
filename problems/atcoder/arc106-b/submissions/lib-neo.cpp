// lib.cpp の incidence_matrix_equation を NeoLibrary のものにした。口は (頂点の数, 辺の並び, b) で、
// 解が無ければ空の列を返す所も同じ。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/compute/graph/incidence_matrix_equation.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
// 解無しの判定のverify
signed main() {
 int N, M;
 in >> N >> M;
 vector<long long> a(N);
 for(int i= 0; i < N; i++) in >> a[i];
 for(int i= 0, b; i < N; i++) in >> b, a[i]-= b;
 EdgeList g(N, M);
 for(int i= 0; i < M; ++i) {
  int u, v;
  in >> u >> v;
  g.es[i]= {--u, --v};
 }
 if(M) out << (incidence_matrix_equation(N, g.es, a).empty() ? "No" : "Yes") << '\n';
 else out << (all_of(begin(a), end(a), [](auto t) { return !t; }) ? "Yes" : "No") << '\n';
 return 0;
}
