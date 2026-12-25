#include <iostream>
#include <vector>
#include "neo/base/engine/query/Mo.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 int n;
 scanner >> n;
 vector<int> a(n);
 for(auto& x: a) scanner >> x;
 int m;
 scanner >> m;
 Mo mo;
 for(int i= 0; i < m; ++i) {
  int l, r;
  scanner >> l >> r, --l;
  mo.query(l, r);
 }
 vector<int> cnt(1000001, 0), ans(m);
 int distinct= 0;
 auto add= [&](int i) {
  if(cnt[a[i]]++ == 0) ++distinct;
 };
 auto erase= [&](int i) {
  if(--cnt[a[i]] == 0) --distinct;
 };
 auto out= [&](int id) { ans[id]= distinct; };
 mo.run_hilbert(add, erase, out);
 for(int i= 0; i < m; ++i) printer << ans[i] << '\n';
}
