// https://judge.yosupo.jp/problem/rooted_tree_isomorphism_classification
// NeoLibrary の rooted_subtree_classes (親の列を受ける版) で、各頂点の部分木の類を求める。骨格 Tree を組まずに
// 親の列をそのまま渡す。入出力は ScannerSimd と PrinterSimd で行う。
#include <span>
#include <vector>
#include "neo/algo/compute/tree/RootedTreeIsomorphism.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N = 0;
 in >> N;
 vector<int> par(N, -1);
 if (N > 1) in >> std::span<int>(par).subspan(1);
 const auto res= rooted_subtree_classes(std::span<const int>(par));
 out.print(res.count);
 out.print(res.cls);
 out.flush();
}
