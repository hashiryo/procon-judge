#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。2*10^5 までの素数をエラトステネスで篩い、累積和の表から
// S に等しい位置を引く。seed 1000 以上が出す P <= 200000 の入力だけで使う。
namespace sumprim2_brute {
struct Table {
  std::vector<unsigned long long> primes, cum;
  Table() {
    const int LIM = 200000;
    std::vector<bool> comp(LIM + 1);
    for (int i = 2; i <= LIM; ++i)
      if (!comp[i]) {
        primes.push_back((unsigned long long)i);
        for (long long j = (long long)i * i; j <= LIM; j += i) comp[(std::size_t)j] = true;
      }
    cum.resize(primes.size() + 1);
    for (std::size_t i = 0; i < primes.size(); ++i) cum[i + 1] = cum[i] + primes[i];
  }
};
inline const Table &table() {
  static const Table t;
  return t;
}
}  // namespace sumprim2_brute

inline unsigned long long run(unsigned __int128 s) {
  using namespace sumprim2_brute;
  const Table &t = table();
  if (s > (unsigned __int128)t.cum.back()) return 0;
  const auto it = std::lower_bound(t.cum.begin(), t.cum.end(), (unsigned long long)s);
  if (it == t.cum.begin() || it == t.cum.end() || *it != (unsigned long long)s) return 0;
  return t.primes[std::size_t(it - t.cum.begin()) - 1];
}
