#pragma once

// 期待出力を作る参照実装 (ライブラリを読まない)。N を 2 と奇数で順に試し割りし、
// 素数 p の指数 e ごとに k(k+1)/2 <= e を満たす最大の k を足す。
inline long long run(unsigned long long n) {
  long long ans = 0;
  for (unsigned long long p = 2; p * p <= n; p += (p == 2 ? 1 : 2)) {
    if (n % p) continue;
    int e = 0;
    for (; n % p == 0; n /= p) ++e;
    int k = 0;
    while ((long long)(k + 1) * (k + 2) / 2 <= e) ++k;
    ans += k;
  }
  if (n > 1) ans += 1;
  return ans;
}
