#include <array>
#include <vector>
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/ds/set/UndoableUnionFind.hpp"
using namespace std;
// 版の木を深さ優先でたどり、巻き戻せる union-find で答える (クエリを先にすべて読むオフライン)。
// unite のクエリ i が版 i + 1 を版 k + 1 から作るので、版ごとの子とクエリを数え上げで束ね、版から戻るときに巻き戻す。
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N, Q;
 in >> N >> Q;
 vector<array<int, 4>> qs(Q);
 in >> qs;
 vector<int> head(Q + 2, 0), ord(Q);
 for(const auto& q: qs) ++head[q[1] + 1];
 for(int j= 1; j <= Q + 1; ++j) head[j]+= head[j - 1];
 for(int i= Q; i--;) ord[--head[qs[i][1] + 1]]= i;
 UndoableUnionFind uf(N);
 vector<int> res(Q), st= {0};  // st の負の値は、巻き戻し先の時刻の ~
 while(!st.empty()) {
  const int x= st.back();
  st.pop_back();
  if(x < 0) {
   uf.rollback(~x);
   continue;
  }
  if(x > 0) {
   st.push_back(~uf.time());
   uf.unite(qs[x - 1][2], qs[x - 1][3]);
  }
  for(int p= head[x]; p < head[x + 1]; ++p) {
   const int i= ord[p];
   if(qs[i][0]) res[i]= uf.same(qs[i][2], qs[i][3]);
   else st.push_back(i + 1);
  }
 }
 vector<int> ans;
 for(int i= 0; i < Q; ++i)
  if(qs[i][0]) ans.push_back(res[i]);
 out.print_lines(ans);
}
