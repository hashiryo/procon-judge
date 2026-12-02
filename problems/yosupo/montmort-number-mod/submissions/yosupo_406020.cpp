#include "pj.hpp"
// Library Checker の montmort_number_mod の最速の提出
// (https://judge.yosupo.jp/submission/406020、Rohan_Kapri、12 ms) の写し。
// 方式: 撹乱順列の数 a_k = k * a_{k-1} + (-1)^k を、Barrett 還元で法 M を取りながら
// 1 度の走査で作る。M は素数とは限らないので割り算は使わない。
// 変えた所は次のとおり。
//   - 入出力 (mmap で読んで 4/8 桁ずつ畳む FastInput と、10000 進の表を引く FastOutput) を
//     pj.hpp の must_scan と print_all に置き換えた。
//   - 使っていないテンプレート (符号付きの読み取り、文字列、bool など) と LOCAL の分岐を落とした。
signed main() {
  int n;
  unsigned m;
  must_scan(scanf("%d %u", &n, &m), 2);
  if (m == 1) {  // 元のソースの Barrett 還元は M >= 2 が前提で、M = 1 では還元しない。
    // 制約は 1 <= M なので、M = 1 のときの答え (全部 0) をここで出す。
    print_all(vector<u32>(n, 0), ' ');
    return 0;
  }

  // Barrett 還元: x mod m を、2^64 の逆数の積と 128 bit の積で作る。
  const unsigned long long mod = m;
  const unsigned long long inv = -1ull / mod + 1;
  auto reduce = [&](unsigned long long x) -> unsigned long long {
    x -= (unsigned long long)((__uint128_t)x * inv >> 64) * mod;
    x += -(x >> 63) & mod;
    return x;
  };

  vector<u32> ans(n);
  unsigned long long res = 0;  // a_1
  long long op = 1;            // (-1)^k の符号
  for (int k = 2; k <= n + 1; ++k) {
    ans[k - 2] = (u32)res;
    res = reduce(res * (unsigned long long)k + (unsigned long long)op);
    op = -op;
  }
  print_all(ans, ' ');
}
