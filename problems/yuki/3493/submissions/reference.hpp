#pragma once

// 比べ相手の参照実装。ライブラリは読まない。
// n = 1 のときは和が N+1 なので、P | N+1 のときだけ成り立つ。n ≠ 1 では和が
// (n^{N+1} - 1)/(n - 1) で、n^{N+1} = 1 かつ n ≠ 1 の元があるかは gcd(N+1, P-1) > 1 と同値。
// 素因数分解はせず、ユークリッドの互除法の gcd だけで判定する。
inline bool run(unsigned long long n, unsigned long long p) {
  unsigned long long a = n + 1, b = p - 1;
  while (b) {
    const unsigned long long t = a % b;
    a = b, b = t;
  }
  return a > 1 || (n + 1) % p == 0;
}
