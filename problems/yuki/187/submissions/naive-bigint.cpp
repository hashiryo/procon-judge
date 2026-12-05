// https://yukicoder.me/problems/no/187
// 手書きの多倍長 (10^9 進) で、合同式を 1 本ずつ普通に足していく。x (0 <= x < lcm) と lcm を
// 厳密に持ち、最後に 10^9 + 7 で割った余りを出す。NeoLibrary を使わない独立な実装。
#include <cstdio>
#include <vector>
using namespace std;
using u32= unsigned;
using u64= unsigned long long;
using u128= unsigned __int128;

static u32 gcd32(u32 a, u32 b) {
 while(b) {
  u32 t= a % b;
  a= b, b= t;
 }
 return a;
}

// a^{-1} mod m (gcd(a, m) = 1、m >= 1)
static u32 inv_mod32(u32 a, u32 m) {
 long long x= 1, y= 0;
 for(u32 b= m; b;) {
  const u32 t= a / b;
  a-= t * b, swap(a, b);
  x-= (long long)t * y, swap(x, y);
 }
 return u32(x < 0 ? x + m : x);
}

static constexpr u32 BASE= 1000000000u;

// 10^9 進の非負整数。下の桁から。
struct Big {
 vector<u32> d;
 Big() {}
 explicit Big(u64 v) {
  while(v) d.push_back(u32(v % BASE)), v/= BASE;
 }
 bool zero() const { return d.empty(); }
 void mul_small(u32 m) {
  u64 carry= 0;
  for(auto& x : d) {
   const u64 t= u64(x) * m + carry;
   x= u32(t % BASE), carry= t / BASE;
  }
  while(carry) d.push_back(u32(carry % BASE)), carry/= BASE;
 }
 void add(const Big& o) {
  if(d.size() < o.d.size()) d.resize(o.d.size(), 0);
  u64 carry= 0;
  for(size_t i= 0; i < d.size(); ++i) {
   const u64 t= u64(d[i]) + (i < o.d.size() ? o.d[i] : 0) + carry;
   d[i]= u32(t % BASE), carry= t / BASE;
  }
  if(carry) d.push_back(u32(carry));
 }
 u32 mod_small(u32 m) const {
  u64 r= 0;
  for(size_t i= d.size(); i--;) r= (r * BASE + d[i]) % m;
  return u32(r);
 }
};

signed main() {
 int n;
 scanf("%d", &n);
 vector<u32> x(n), y(n);
 bool all_zero= true;
 for(int i= 0; i < n; ++i) {
  scanf("%u %u", &x[i], &y[i]);
  x[i]%= y[i];
  if(x[i]) all_zero= false;
 }
 Big len(1), sol;
 for(int i= 0; i < n; ++i) {
  const u32 mi= y[i], ri= x[i];
  const u32 lm= len.mod_small(mi), g= gcd32(lm, mi), sm= sol.mod_small(mi);
  const u32 diff= u32((u64(ri) + mi - sm) % mi);
  if(diff % g) {
   puts("-1");
   return 0;
  }
  const u32 mq= mi / g;
  u32 t= 0;
  if(mq > 1) t= u32(u64(diff / g) * inv_mod32((lm / g) % mq, mq) % mq);
  if(t) {
   Big add= len;
   add.mul_small(t);
   sol.add(add);
  }
  len.mul_small(mq);
 }
 constexpr u32 MOD= 1000000007u;
 printf("%u\n", (all_zero ? len : sol).mod_small(MOD));
}
