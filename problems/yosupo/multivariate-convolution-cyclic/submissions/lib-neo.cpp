#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/multivariate_cyclic.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
// 法 p は実行時 (ZMod<0>)。N_i は p - 1 の約数なので、p の原始根 g から N_i 乗根 g^{(p-1)/N_i} を作って渡す。
// 短い軸は DFT、長い軸は 1 本の巡回にまとめて 3 素数の NTT と Garner (Crt) で畳み込む。入出力は ScannerSimd と PrinterSimd。
static unsigned pow_mod(unsigned a, unsigned long long e, unsigned p) {
 unsigned long long r= 1, b= a;
 for (; e; e>>= 1, b= b * b % p)
  if (e & 1) r= r * b % p;
 return unsigned(r);
}
static unsigned primitive_root(unsigned p) {
 unsigned m= p - 1;
 vector<unsigned> pf;
 for (unsigned q= 2; 1ull * q * q <= m; ++q)
  if (m % q == 0) {
   pf.push_back(q);
   while (m % q == 0) m/= q;
  }
 if (m > 1) pf.push_back(m);
 for (unsigned g= 2;; ++g) {
  bool ok= true;
  for (unsigned q: pf)
   if (pow_mod(g, (p - 1) / q, p) == 1) ok= false;
  if (ok) return g;
 }
}
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 unsigned p;
 int k;
 in >> p >> k;
 vector<int> ns(k);
 size_t n= 1;
 for (auto& x: ns) in >> x, n*= size_t(x);
 using Z= ZMod<0>;
 Z::set_mod(p);
 vector<Z> f(n), g(n), roots(k);
 in >> f >> g;
 if (k > 0) {
  const Z pr= Z::raw(primitive_root(p));
  for (int i= 0; i < k; ++i) roots[i]= pr.pow((unsigned long long)(p - 1) / (unsigned)ns[i]);
 }
 const auto h= multivariate_convolve_cyclic<Crt>(ns, roots, std::move(f), std::move(g));
 out.print(h);
 out.flush();
 return 0;
}
