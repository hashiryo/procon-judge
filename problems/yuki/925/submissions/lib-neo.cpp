// yukicoder No.925 紲星 Extra。NeoLibrary の重み付き動的 wavelet matrix。
// 値は 0 以上 2^40 未満、和は 64 bit に収まる。
#include <algorithm>
#include <cstdio>
#include <vector>
#include "neo/base/ds/range/DynamicWaveletMatrixSum.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

using namespace std;
Scanner in;
Printer out;

signed main() {
  int N, Q;
  in >> N >> Q;
  vector<unsigned long long> a(N);
  for (auto &x : a) in >> x;
  DynamicWaveletMatrixSum<unsigned long long, 40> wm(a);
  long long s = 0;
  while (Q--) {
    int op;
    in >> op;
    if (op == 1) {
      long long X, Y;
      in >> X >> Y;
      (X ^= s) &= (1ll << 16) - 1;
      (Y ^= s) &= (1ll << 40) - 1;
      --X;
      wm.set((int)X, (unsigned long long)Y);
    } else {
      long long L, R;
      in >> L >> R;
      (L ^= s) &= (1ll << 16) - 1;
      (R ^= s) &= (1ll << 16) - 1;
      if (L > R) swap(L, R);
      --L;
      int len = (int)(R - L);
      long long x = (long long)wm.kth_smallest((int)L, (int)R, len / 2);
      auto [clt, slt] = wm.count_sum_lt((int)L, (int)R, (unsigned long long)x);
      long long total = (long long)wm.sum((int)L, (int)R);
      long long ans = total - 2 * (long long)slt - x * (len - 2 * clt);
      out << ans << '\n';
      s ^= ans;
    }
  }
  return 0;
}
