#include "pj.hpp"
// Library Checker の graph/st_numbering を、NeoLibrary の st_numbering
// (neo/algo/decide/graph/st_numbering.hpp) で解く。頂点の順列 p を、p の小さい側から大きい側へ
// 辺を向けたとき、どの頂点も s から t へのパスに載るように作る (s が 0、t が n - 1)。
// st_numbering は Lempel–Even–Cederbaum の方法で番号付けを作り、st 順序が無ければ空を返す。
// 出力は Yes のあとに頂点ごとの番号 (0 始まり) を 1 行に並べ、無ければ No (問題の形)。
// 写し (yosupo_262729.cpp) は同じ方法で、打ち切りの 3 つも同じ形。
#include "neo/algo/decide/graph/st_numbering.hpp"

signed main() {
  int T;
  must_scan(scanf("%d", &T), 1);
  vector<array<int, 2>> es;
  while (T--) {
    int N, M, s, t;
    must_scan(scanf("%d %d %d %d", &N, &M, &s, &t), 4);
    es.resize(M);
    for (auto& [u, v] : es) must_scan(scanf("%d %d", &u, &v), 2);
    const vector<int> pos = st_numbering(N, es, s, t);
    if (pos.empty()) {
      fputs("No\n", stdout);
    } else {
      fputs("Yes\n", stdout);
      print_all(pos, ' ');
    }
  }
  return 0;
}
