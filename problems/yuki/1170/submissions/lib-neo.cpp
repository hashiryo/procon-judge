// lib.cpp の RangeToRangeGraph と StronglyConnectedComponents を NeoLibrary のものにした。アルゴリズムは変えない。
// 今の Library の scc(i) は頂点 i の成分の番号なので、scc.comp[i] に直した。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/decide/graph/strongly_connected_components.hpp"
#include "neo/base/ds/graph/RangeToRangeGraph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, A, B;
 in >> N >> A >> B;
 vector<int> x(N);
 for(int i= 0; i < N; ++i) in >> x[i];
 RangeToRangeGraph<void> r2r(N);
 for(int i= 0; i < N; ++i) {
  int l= lower_bound(x.begin(), x.end(), x[i] + A) - x.begin();
  int r= upper_bound(x.begin(), x.end(), x[i] + B) - x.begin();
  r2r.add_to_range(i, l, r), r2r.add_from_range(l, r, i);
 }
 // 無向グラフだと思うと全部くっついちゃうので 例えばUFとかは使えない
 StronglyConnectedComponents scc= strongly_connected_components(r2r.n, r2r.es);
 const int C= scc.count;
 vector<int> cnt(C, 0);
 for(int i= 0; i < N; ++i) ++cnt[scc.comp[i]];
 for(int i= 0; i < N; ++i) out << cnt[scc.comp[i]] << '\n';
 return 0;
}
