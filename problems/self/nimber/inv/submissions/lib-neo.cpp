#include <cstdint>
#include <random>
#include <cassert>
#include "neo/base/core/algebra/GF2p64.hpp"
using namespace std;
// 今の Library の Nimber の検査と同じ乱数と確かめ方。GF2p64 は nimber の体と同型なので、
// from_nimber で移して割り算し、to_nimber で戻して確かめる。
void test(int X) {
 mt19937 mt(X);
 uniform_int_distribution<uint64_t> rng(1, uint64_t(-1));
 static constexpr int N= 100000;
 static GF2p64 a[N], b[N], c[N];
 for(int i= 0; i < N; i++) a[i]= GF2p64::from_nimber(rng(mt)), b[i]= GF2p64::from_nimber(rng(mt)), c[i]= a[i] * b[i];
 for(int i= 0; i < N; i++) {
  GF2p64 ans= c[i] / b[i];
  assert(ans == a[i]);
  assert(ans.to_nimber() == a[i].to_nimber());
 }
}
signed main() {
 test(0), test(1);
 return 0;
}
