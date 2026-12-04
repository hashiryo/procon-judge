#include <cstdio>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/multivariate.hpp"
using namespace std;
// 法 p は実行時 (ZMod<0>)。N_i は p - 1 の約数なので、p の原始根 g から N_i 乗根 g^{(p-1)/N_i} を作り、
// 各軸を等比数列の上の評価 (chirp-z) で回す巡回の多変数畳み込みに渡す。核は 3 素数の NTT と Garner (Crt)。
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
 int p, k;
 if (scanf("%d %d", &p, &k) != 2) return 1;
 vector<int> ns(k);
 for (auto& x: ns) scanf("%d", &x);
 size_t n= 1;
 for (int e: ns) n*= size_t(e);
 using Z= ZMod<0>;
 Z::set_mod((unsigned)p);
 vector<Z> f(n), g(n);
 for (auto& x: f) {
  unsigned v;
  scanf("%u", &v);
  x= Z::raw(v);
 }
 for (auto& x: g) {
  unsigned v;
  scanf("%u", &v);
  x= Z::raw(v);
 }
 vector<Z> roots(k);
 if (k > 0) {
  const Z pr= Z::raw(primitive_root((unsigned)p));
  for (int i= 0; i < k; ++i) roots[i]= pr.pow((unsigned long long)(p - 1) / (unsigned)ns[i]);
 }
 const auto h= multivariate_convolve_cyclic<Crt>(ns, roots, f, g);
 for (size_t i= 0; i < n; ++i) printf("%u%c", h[i].val(), i + 1 == n ? '\n' : ' ');
 return 0;
}
