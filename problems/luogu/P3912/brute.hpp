#pragma once
#include <vector>
// pj testdata crosscheck の愚直解。エラトステネスの篩で n 以下の素数の個数を数える O(n log log n)。
// seed 1000 以上が出す n <= 10^6 の入力だけで使う。
inline unsigned long long p3912_pi_sieve(unsigned long long n) {
  if (n < 2) return 0;
  std::vector<bool> composite(n + 1, false);
  unsigned long long count = 0;
  for (unsigned long long i = 2; i <= n; ++i) {
    if (composite[i]) continue;
    ++count;
    for (unsigned long long j = i * i; j <= n; j += i) composite[j] = true;
  }
  return count;
}
// 提出と同じ口。n 以下の素数の個数。
inline unsigned long long run(unsigned long long n) { return p3912_pi_sieve(n); }
