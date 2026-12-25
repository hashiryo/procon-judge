#include <iostream>
#include <vector>
#include "neo/base/ds/tree/EulerTourTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
// lib.cpp (今の Library) と同じ形で、EulerTourTree だけ NeoLibrary のものにした。
struct RaddQ {
 using T = long long;
 using E = long long;
 static T ti() { return 0; }
 static T op(T a, T b) { return a + b; }
 static void mp(T& t, E e, int sz) { t += e * sz; }
 static void cp(E& pre, E suf) { pre += suf; }
};
signed main() {
 int N;
 in >> N;
 int r[N];
 for (int i = 0; i < N; i++) in >> r[i];
 EulerTourTree<RaddQ> ett(N);
 vector<int> tree[N];
 for (int i = 0; i < N - 1; i++) {
  int u, v;
  in >> u >> v;
  u--, v--;
  if (u > v) swap(u, v);
  ett.link(u, v);
  tree[v].push_back(u);
 }
 for (int v = N; v--;) {
  ett.apply_tree(v, 1);
  for (int u : tree[v]) ett.cut(u, v);
 }
 long long ans = 1;
 for (int i = 0; i < N; i++) (ans *= r[i] + ett.get(i)) %= int(1e9 + 7);
 out << ans << '\n';
 return 0;
}
