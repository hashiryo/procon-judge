#include <cstdint>
#include <random>
#include <cassert>
#include "neo/base/core/algebra/GF2p64.hpp"
using namespace std;
// 今の Library の Nimber の検査と同じ乱数と確かめ方。標数 2 では 2 乗が全単射なので、
// 平方根はどの元にも 1 つだけあり、sqrt は a に戻る。
void test(int X) {
 mt19937 mt(X);
 uniform_int_distribution<uint64_t> rng(0, uint64_t(-1));
 static constexpr int N= 100000;
 static GF2p64 a[N], b[N];
 for(int i= 0; i < N; i++) a[i]= GF2p64::from_nimber(rng(mt)), b[i]= a[i] * a[i];
 for(int i= 0; i < N; i++) {
  GF2p64 ans= b[i].sqrt();
  assert(ans == a[i]);
  assert(ans.to_nimber() == a[i].to_nimber());
 }
}
signed main() {
 test(0), test(1);
 return 0;
}
