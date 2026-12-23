// NeoLibrary の matrix_tree (行列木定理、neo/algo/count/graph/matrix_tree.hpp) で全域木の数を求める。
// 中では入力の辺の列からラプラシアンを作り、頂点 0 の行と列を除いた行列式を det で求める。
#include <utility>
#include <vector>
#include "neo/algo/count/graph/matrix_tree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
int main() {
 using Z= ZMod<998244353>;
 ScannerSimd in;
 Printer out;
 int N, M;
 in >> N >> M;
 std::vector<std::pair<int, int>> es(M);
 in >> es;
 out.print(matrix_tree<Z>(N, es));
 return 0;
}
