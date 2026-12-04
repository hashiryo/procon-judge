// 辞書順の最大二部マッチングの verify。NeoLibrary の BipartiteMatching と make_lexicographic で解く。
#include "pj.hpp"
#include <array>
#include <vector>
#include "neo/algo/optimize/matching/BipartiteMatching.hpp"

signed main() {
  int N;
  must_scan(scanf("%d", &N), 1);
  const int L = N - 1;
  std::vector<std::array<int, 2>> es;
  for (int i = 0; i < L; ++i)
    for (int j = 0; j < L; ++j) {
      int x;
      must_scan(scanf("%d", &x), 1);
      if (x) es.push_back({j, i});
    }
  BipartiteMatching bm(L, L, es);
  bm.make_lexicographic();
  if (bm.size() < L) {
    printf("no\n");
    return 0;
  }
  printf("yes\n");
  for (int i = 0; i < L; ++i) printf("%d\n", bm.mate(i) - L + 1);
  return 0;
}
