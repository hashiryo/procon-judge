// https://yukicoder.me/problems/no/137
// f(x) = Π (1 - x^{A_i}) を作り、[x^M] 1/f(x) を Bostan–Mori で求める (今の Library の lib.cpp と同じ算法)。
// 法 1234567891 は 2^30 以上なので ZMod では持てない。新しく置いた RuntimeMod64 (任意の 64 bit の法) で持ち、
// 畳み込みは 3 つの NTT 素数の下で回して Garner で法に戻す (crt.hpp の核と同じ作りで、Garner だけ 64 bit の法向け)。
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
// 同じ作りで RuntimeMod64 向けに置く。Garner の戻りを 128 bit で法に落とす。
struct Crt64 {
 template <class K> static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
  const u64 M= K::mod();
  if(M == 1) {
   std::fill(out, out + (hi - lo), K::raw(0));
   return;
  }
  const int sz= n + m - 1, mn= std::min(n, m);
  const u128 mm= u128(M - 1) * (M - 1);
  if(mn < 60 || u128(mn) > PROD / mm) {
   Naive::convolve_range(a, n, b, m, lo, hi, out);
   return;
  }
  std::vector<u32> xa(n), xb(m), rs(std::size_t(3) * sz);
  for(int t= 0; t < 3; ++t) {
   const u32 q= crt_internal::PRIMES[t];
   for(int i= 0; i < n; ++i) xa[i]= u32(a[i].val() % q);
   for(int i= 0; i < m; ++i) xb[i]= u32(b[i].val() % q);
   Crt::conv_at(t, xa.data(), n, xb.data(), m, sz, rs.data() + std::size_t(t) * sz);
  }
  const u64 p0= crt_internal::PRIMES[0], p1= crt_internal::PRIMES[1], p2= crt_internal::PRIMES[2];
  const u64 w1= p0 % M, w2= u64((u128)p0 * p1 % M), i01= crt_internal::GT.iw[1], i012= crt_internal::GT.iw[2], wm21= crt_internal::GT.wm[2][1];
  for(int k= lo; k < hi; ++k) {
   const u64 r0= rs[k], r1= rs[sz + k], r2= rs[2 * sz + k];
   const u64 c1= u64((r1 + p1 - r0 % p1) % p1) * i01 % p1;
   const u64 xq= (r0 % p2 + c1 * wm21) % p2;
   const u64 c2= u64((r2 + p2 - xq) % p2) * i012 % p2;
   out[k - lo]= K::raw(u64((u128(c1) * w1 + u128(c2) * w2 + r0) % M));
  }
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
