#include <iostream>
#include "neo/base/core/nt/quotient.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/algo/count/nt/sum_on_primes.hpp"
#include "neo/base/core/nt/enumerate_primes.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 unsigned N, k;
 in >> N >> k;
 auto pi= power_sum_on_primes<unsigned>(N, 0);
 auto eq= enumerate_quotients(N);
 auto primes= enumerate_primes((unsigned)sqrt(N));
 CumSumQuotient<unsigned> f(N);
 for(int i= primes.size(); i--;) {
  unsigned p= primes[i], p2= p * p, pk= 1;
  for(unsigned e= k, b= p;; b*= b) {
   if(e & 1) pk*= b;
   if(!(e>>= 1)) break;
  }
  for(int j= eq.size(); j--;) {
   unsigned n= get<0>(eq[j]);
   if(n < p2) break;
   auto& cur= f[n];
   for(unsigned pw= p; uint64_t(pw) * p <= n; pw*= p) {
    unsigned m= n / pw;
    cur+= pk * (pi(m) - i) + f[m];
   }
  }
 }
 for(auto [q, l, r]: eq) f[q]+= pi(q);
 DirichletSeries<unsigned> F(N, f);
 out << (get_phi<unsigned>(N) * F).sum() * 2 - F.sum() << '\n';
 return 0;
}
