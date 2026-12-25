#include <iostream>
#include <vector>
#include "neo/base/engine/query/Mo.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 int N;
 scanner >> N;
 vector<int> A(N), cnt(N), sum(N + 2);
 for(int i= 0; i < N; i++) scanner >> A[i], A[i]--;
 Mo mo;
 int Q;
 scanner >> Q;
 vector<int> x(Q), y(Q), ans(Q);
 for(int q= 0; q < Q; q++) {
  int l, r;
  scanner >> l >> r >> x[q] >> y[q];
  mo.query(--l, r);
 }
 auto add= [&](int k) { sum[++cnt[A[k]]]++; };
 auto erase= [&](int k) { sum[cnt[A[k]]--]--; };
 auto out= [&](int q) { ans[q]= sum[x[q]] - sum[y[q] + 1]; };
 mo.run(add, erase, out);
 for(int q= 0; q < Q; q++) printer << ans[q] << '\n';
 return 0;
}
