// NeoLibrary の matrix_tree_directed_from_root (行列木定理、neo/algo/count/graph/matrix_tree.hpp) で、
// 根 r から全ての頂点に到達できる全域有向木の数を求める。中では入力の辺 u -> v から入次数のラプラシアンを作り、
// 根の行と列を除いた行列式を det で求める。
#include <utility>
#include <vector>
#include "neo/algo/count/graph/matrix_tree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
int main() {
 using Z= ZMod<998244353>;
 ScannerSimd in;
 Printer out;
 int N, M, r;
 in >> N >> M >> r;
 std::vector<std::pair<int, int>> es(M);
 in >> es;
 out.print(matrix_tree_directed_from_root<Z>(N, es, r));
 return 0;
}
