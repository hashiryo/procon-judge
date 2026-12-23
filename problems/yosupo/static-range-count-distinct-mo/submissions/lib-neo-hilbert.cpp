// https://judge.yosupo.jp/problem/static_range_count_distinct
// 既にある base の harness の問題 (per-query で答える wavelet matrix の比較) とは別に、
// クエリを全部読んでから並べ替える Mo を測る raw の問題として置く。こちらはヒルベルト順。
#include <algorithm>
#include <utility>
#include <vector>
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/engine/query/Mo.hpp"
using namespace std;

signed main() {
 ScannerSimd in;
 PrinterSimd printer;
 int n, q;
 in >> n >> q;
 vector<int> a(n);
 vector<pair<int, int>> qs(q);
 in >> a >> qs;
 // 座標圧縮
 vector<int> xs(a);
 sort(xs.begin(), xs.end());
 xs.erase(unique(xs.begin(), xs.end()), xs.end());
 for(auto& x: a) x= (int)(lower_bound(xs.begin(), xs.end(), x) - xs.begin());
 Mo mo;
 for(auto [l, r]: qs) mo.query(l, r);
 vector<int> cnt(xs.size(), 0), ans(q);
 int distinct= 0;
 auto add= [&](int i) {
  if(cnt[a[i]]++ == 0) ++distinct;
 };
 auto erase= [&](int i) {
  if(--cnt[a[i]] == 0) --distinct;
 };
 auto out= [&](int id) { ans[id]= distinct; };
 mo.run_hilbert(add, erase, out);
 printer.print_lines(ans);
}
