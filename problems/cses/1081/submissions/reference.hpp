#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。値ごとの個数を数え、大きい d から順に、d の倍数が 2 個以上あるかを
// 倍数の走査で見る。最初に見つかった d が答え。
inline unsigned long long run(const std::vector<unsigned int> &a) {
  unsigned M = 1;
  for (auto x : a) M = std::max(M, x);
  std::vector<int> freq((std::size_t)M + 1, 0);
  for (auto x : a) ++freq[x];

  for (unsigned d = M; d >= 1; --d) {
    int cnt = 0;
    for (unsigned m = d; m <= M; m += d) cnt += freq[m];
    if (cnt >= 2) return d;
  }
  return 1;
}
