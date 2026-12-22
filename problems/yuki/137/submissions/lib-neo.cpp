// https://yukicoder.me/problems/no/137
// f(x) = Π (1 - x^{A_i}) を作り、[x^M] 1/f(x) を Bostan–Mori で求める (今の Library の lib.cpp と同じ算法)。
// 法 1234567891 は 2^30 以上なので ZMod では持てない。新しく置いた RuntimeMod64 (任意の 64 bit の法) で持ち、
// 畳み込みは 3 つの NTT 素数の下で回し、混合基数の桁から法に戻す (crt.hpp の部品を使い、最後の和だけ 64 bit の法向けに書く)。
#include <algorithm>
#include <cstddef>
#include <vector>
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/naive.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/mod64.hpp"
using namespace std;
namespace conv64 {
using u32= unsigned;
using u64= unsigned long long;
using u128= unsigned __int128;
// 畳み込みに使う 3 素数の積。真の係数 min(n, m) (M - 1)^2 がこれを超える形は二重ループに落とす。
constexpr u128 PROD= (u128)crt_internal::PRIMES[0] * crt_internal::PRIMES[1] * crt_internal::PRIMES[2];
// 64 bit の法 (偶数でもよい) の畳み込みの核。crt.hpp の Crt は ZMod (2^30 未満) 専用なので、
// その部品で RuntimeMod64 向けに置く。桁の和を 128 bit で取ってから法に落とす。
struct Crt64 {
 template <class K> static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
  const u64 M= K::mod();
  if(M == 1) {
   std::fill(out, out + (hi - lo), K::raw(0));
   return;
  }
  const int mn= std::min(n, m);
  const u128 mm= u128(M - 1) * (M - 1);
  if(mn < 60 || u128(mn) > PROD / mm) {
   Naive::convolve_range(a, n, b, m, lo, hi, out);
   return;
  }
  using namespace crt_internal;
  const std::size_t size= std::size_t(hi - lo);
  Row xa(n), xb(m), rs(size * 3);
  Crt::each<3>(3, [&]<int T, u32 P>() {
   for(int i= 0; i < n; ++i) xa[i]= u32(a[i].val() % P);
   for(int i= 0; i < m; ++i) xb[i]= u32(b[i].val() % P);
   Crt::conv_at<P>(xa.data(), n, xb.data(), m, lo, hi, rs.data() + size * T);
  });
  const u64 w1= PRIMES[0] % M, w2= u64((u128)PRIMES[0] * PRIMES[1] % M);
  mixed_radix(rs.data(), size, 3, hi - lo, [&](const u32 (*c)[BLOCK], int k, int len) {
   for(int i= 0; i < len; ++i) out[k + i]= K::raw(u64((u128(c[1][i]) * w1 + u128(c[2][i]) * w2 + c[0][i]) % M));
  });
 }
};
}  // namespace conv64
signed main() {
 Scanner in;
 Printer out;
 const int N= in.read();
 const unsigned long long target= in.read();
 RuntimeMod64::set_mod(1234567891);
 using Mint= RuntimeMod64;
 vector<Mint> f= {Mint(1)};
 for(int i= 0; i < N; ++i) {
  const int A= in.read();
  vector<Mint> g(A + 1);
  g[0]= 1, g[A]= -1, f= convolve<conv64::Crt64>(f, g);
 }
 out.print(div_at<Mint, conv64::Crt64>({1}, f, target));
 return 0;
}
