#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。n 以下のすべての数の合成数の表を素直な
// エラトステネスの篩で作り、素数を小さい順に集めて k 番目を引く。
// seed 1000 以上が出す n <= 10^6 の入力だけで使う。
inline std::vector<unsigned> run(unsigned n, const std::vector<unsigned> &ks) {
  std::vector<bool> composite((std::size_t)n + 1, false);
  std::vector<unsigned> ps;
  for (unsigned i = 2; i <= n; ++i) {
    if (composite[i]) continue;
    ps.push_back(i);
    for (unsigned long long j = (unsigned long long)i * i; j <= n; j += i)
      composite[(std::size_t)j] = true;
  }
  std::vector<unsigned> res;
  res.reserve(ks.size());
  for (auto k : ks) res.push_back(ps[k - 1]);
  return res;
}
