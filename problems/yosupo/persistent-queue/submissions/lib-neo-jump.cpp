// NeoLibrary の IncrementalTree (neo/base/ds/tree/IncrementalTree.hpp)。版を (末尾の節, 長さ) で持つ。末尾へ足すのは
// 葉を 1 つ足すこと、先頭は末尾から長さ - 1 個上の祖先。
#include <utility>
#include <vector>
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/ds/tree/IncrementalTree.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int Q;
 in >> Q;
 IncrementalTree t(Q + 1);
 vector<int> val(Q + 1);
 vector<pair<int, int>> S(Q + 1);  // (末尾の節, 長さ)
 S[0]= {t.add_root(), 0};
 for(int i= 1; i <= Q; ++i) {
  int op, k;
  in >> op >> k;
  const auto [v, len]= S[k + 1];
  if(op == 0) {
   int x;
   in >> x;
   const int w= t.add_leaf(v);
   val[w]= x, S[i]= {w, len + 1};
  } else {
   out << val[t.la(v, len - 1)] << '\n';
   S[i]= {v, len - 1};
  }
 }
}
