#pragma once

// pj testdata crosscheck の愚直解。i = 1 から n まで k mod i を 1 つずつ足す。
// seed 1000 以上が出す、n <= 10^5 の小さい入力だけで使う。
inline unsigned long long run(unsigned long long n, unsigned long long k) {
  unsigned long long s = 0;
  for (unsigned long long i = 1; i <= n; ++i) s += k % i;
  return s;
}
