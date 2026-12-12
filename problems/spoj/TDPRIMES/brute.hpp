#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。n 未満の合成数の表を素直な篩で作り、素数を小さい順に
// 数えながら 1 個目、101 個目、… を採る。seed 1000 以上が出す n <= 10^6 の入力だけで使う。
inline std::vector<unsigned> run(unsigned n) {
  std::vector<unsigned> res;
  std::vector<bool> composite((std::size_t)n + 1, false);
  unsigned rank = 0;
  for (unsigned i = 2; i < n; ++i) {
    if (composite[i]) continue;
    ++rank;
    if (rank % 100 == 1) res.push_back(i);
    for (unsigned long long j = (unsigned long long)i * i; j < n; j += i)
      composite[(std::size_t)j] = true;
  }
  return res;
}
