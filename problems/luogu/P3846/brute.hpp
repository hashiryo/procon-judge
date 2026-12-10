#pragma once
// pj testdata crosscheck の愚直解。l = 0, 1, 2, ... と b^l mod p を順に作り、最初に n に
// 当たる l を返す。b の位数は p-1 を割るので、解があるなら l < p で見つかる。
// seed 1000 以上が出す p <= 10^4 の入力だけで使う。
inline long long run(unsigned long long p, unsigned long long b, unsigned long long n) {
  unsigned long long v = 1 % p;
  for (unsigned long long l = 0; l < p; ++l) {
    if (v == n) return (long long)l;
    v = (unsigned __int128)v * b % p;
  }
  return -1;
}
