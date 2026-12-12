#pragma once

// 比べ相手の参照実装。ライブラリは読まない。
// 係数を A > 0 に直すと、A n^2 + B n + C < 0 を満たす整数 n がちょうど 2 解の間の整数で、
// それは連続した区間になる。2 解は |x| <= (|B| + √(B^2 + 4|A||C|)) / (2|A|) <= 1.62×10^6 に
// あるので、-2×10^6 から 2×10^6 までの整数を全部確かめる。
inline unsigned long long run(long long a, long long b, long long c) {
  if (a < 0) a = -a, b = -b, c = -c;
  long long cnt = 0;
  for (long long n = -2000000; n <= 2000000; ++n) {
    const __int128 f = (__int128)a * n * n + (__int128)b * n + c;
    if (f < 0) ++cnt;
  }
  return (unsigned long long)cnt;
}
