#include <iostream>
#include <set>
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using i128= __int128;
using u128= unsigned __int128;
static u128 gcd128(u128 a, u128 b) {
 while(b) {
  u128 t= a % b;
  a= b, b= t;
 }
 return a;
}
struct Key {
 i128 a, b, c;
 bool operator<(const Key& o) const { return a != o.a ? a < o.a : (b != o.b ? b < o.b : c < o.c); }
};
signed main() {
 using K= long long;
 int N, k;
 in >> N >> k;
 vector<Point<K>> ps(N);
 for(auto& p: ps) in >> p;
 if(k == 1) {
  out << "Infinity" << '\n';
  return 0;
 }
 set<Key> lines;
 for(int i= 0; i < N; ++i)
  for(int j= 0; j < i; ++j) {
   int cnt= 0;
   for(int l= 0; l < N; ++l)
    if(!sgn(cross(ps[j] - ps[i], ps[l] - ps[i]))) ++cnt;
   if(cnt < k) continue;
   i128 a= (i128)ps[j].y - ps[i].y, b= (i128)ps[i].x - ps[j].x;
   i128 c= (i128)ps[j].x * ps[i].y - (i128)ps[i].x * ps[j].y;
   u128 g= gcd128(gcd128(a < 0 ? -a : a, b < 0 ? -b : b), c < 0 ? -c : c);
   if(g > 1) a/= (i128)g, b/= (i128)g, c/= (i128)g;
   if(a < 0 || (a == 0 && b < 0)) a= -a, b= -b, c= -c;
   lines.insert({a, b, c});
  }
 out << (long long)lines.size() << '\n';
 return 0;
}
