#include <cstddef>
#include <vector>
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/ds/set/PersistentUnionFind.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N, Q;
 in >> N >> Q;
 vector<array<int, 4>> qs(Q);
 in >> qs;
 // 初期の配列 (N / 63 節ほど) と、union 1 回あたり 2 回の set (M = 64 で 3 段) の分。
 PersistentUnionFind::reserve(std::size_t(N) / 32 + std::size_t(Q) * 8 + 1);
 vector<PersistentUnionFind> uf(Q + 1);
 uf[0] = PersistentUnionFind(N);
 vector<int> ans;
 for(int i= 1; i <= Q; ++i) {
  const auto [t, k, u, v]= qs[i - 1];
  if(t) ans.push_back(uf[k + 1].same(u, v));
  else uf[i] = uf[k + 1].unite(u, v);
 }
 out.print_lines(ans);
}
