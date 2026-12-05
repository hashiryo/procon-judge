// https://judge.yosupo.jp/problem/rooted_tree_isomorphism_classification
// 根付き木の同型の分類を NeoLibrary の rooted_subtree_classes で行う。骨格 Tree を親の列から組み、
// 各頂点の部分木の類を 0 から詰めて出力する。分類は子の類の列を整列して表で引く決定的な方法 (AHU) で、
// 乱数のハッシュも、値の並べ替えによる圧縮も使わない。
#include <vector>
#include "neo/algo/compute/tree/RootedTreeIsomorphism.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/tree/Tree.hpp"
using namespace std;
signed main() {
 Scanner in;
 Printer out;
 const int N= in.read();
 vector<int> par(N, -1);
 for(int i= 1; i < N; ++i) par[i]= in.read();
 const Tree t(par);
 const auto res= rooted_subtree_classes(t);
 out << res.count << '\n';
 for(int i= 0; i < N; ++i) out << res.cls[i] << " \n"[i == N - 1];
 return 0;
}
