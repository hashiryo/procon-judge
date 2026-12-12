#pragma once
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。n = 10^6 までの素数の表を素直な篩で作り、
// k 番目を引く。seed 1000 以上が出す k <= 10000 の入力だけで使う。
inline std::vector<unsigned> run(const std::vector<unsigned> &ks) {
  unsigned need = 1;
  for (auto k : ks) need = k > need ? k : need;
  const unsigned n = 1000000;
  std::vector<bool> composite((std::size_t)n + 1, false);
  std::vector<unsigned> ps;
  for (unsigned i = 2; i <= n; ++i) {
    if (composite[i]) continue;
    ps.push_back(i);
    if (ps.size() >= need) break;
    for (unsigned long long j = (unsigned long long)i * i; j <= n; j += i)
      composite[(std::size_t)j] = true;
  }
  std::vector<unsigned> res;
  res.reserve(ks.size());
  for (auto k : ks) res.push_back(ps[k - 1]);
  return res;
}
