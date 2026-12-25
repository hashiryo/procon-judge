#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/ds/tree/Tree.hpp"
#include "neo/base/engine/query/MoOnTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 int n, q;
 scanner >> n >> q;
 vector<int> c(n);
 for (auto &x : c) scanner >> x;
 vector<int> xs = c;
 sort(xs.begin(), xs.end()), xs.erase(unique(xs.begin(), xs.end()), xs.end());
 for (auto &x : c) x = lower_bound(xs.begin(), xs.end(), x) - xs.begin();
 vector<array<int, 2>> es(n - 1);
 for (auto &[u, v] : es) scanner >> u >> v, --u, --v;
 Tree tree(n, es, 0);
 MoOnTree mo(tree);
 for (int i = 0; i < q; ++i) {
  int u, v;
  scanner >> u >> v, --u, --v;
  mo.query(u, v);
 }
 mo.build(0);
 vector<int> cnt(xs.size(), 0), ans(q);
 int distinct = 0;
 auto toggle = [&](int v, bool entering) {
  const int x = c[v];
  if (entering) {
   if (cnt[x]++ == 0) ++distinct;
  } else {
   if (--cnt[x] == 0) --distinct;
  }
 };
 auto out = [&](int id) { ans[id] = distinct; };
 mo.run(toggle, out);
 for (int i = 0; i < q; ++i) printer << ans[i] << '\n';
}
