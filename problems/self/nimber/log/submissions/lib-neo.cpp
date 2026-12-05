#include <cstdint>
#include <random>
#include <cassert>
#include "neo/base/core/algebra/GF2p64.hpp"
using namespace std;
// 今の Library の Nimber の検査と同じ乱数と確かめ方。log(base) は、この値が base の何乗かを返す。
void test(int X) {
 mt19937 mt(X);
 uniform_int_distribution<uint64_t> rng(0, uint64_t(-1));
 static constexpr int N= 1000;
 static GF2p64 a[N], b[N];
 static uint64_t x[N];
 for(int i= 0; i < N; i++) a[i]= GF2p64::from_nimber(rng(mt)), x[i]= rng(mt), b[i]= a[i].pow(x[i]);
 for(int i= 0; i < N; i++) {
  uint64_t ans= b[i].log(a[i]);
  assert(a[i].pow(ans) == b[i]);
 }
}
signed main() {
 test(0), test(1);
 return 0;
}
