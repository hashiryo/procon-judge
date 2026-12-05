// https://atcoder.jp/contests/abc331/tasks/abc331_f
// 今の Library の SegmentTree に、前向きと後ろ向きの多項式ハッシュのモノイドを載せる。
// 法は 2^61 - 1 で、基数はプロセスごとに乱択する。
// NeoLibrary の monoid::PolyHash61 を使う lib-neo.cpp とは、木の中身が違う。
#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include "mylib/data_structure/SegmentTree.hpp"
using namespace std;
namespace {
using u64= unsigned long long;
constexpr u64 M= (u64(1) << 61) - 1;
inline u64 mul(u64 a, u64 b) {
 const unsigned __int128 t= (unsigned __int128)a * b;
 const u64 r= (u64(t) & M) + u64(t >> 61);
 return r >= M ? r - M : r;
}
inline u64 add(u64 a, u64 b) {
 const u64 r= a + b;
 return r >= M ? r - M : r;
}
inline u64 base() {
 static const u64 b= [] {
  random_device rd;
  u64 z= (u64(rd()) << 32 | rd()) ^ u64(chrono::steady_clock::now().time_since_epoch().count());
  z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  z^= z >> 31;
  return z % (M - 512) + 256;
 }();
 return b;
}
// 前向きのハッシュ h、後ろ向きのハッシュ hr、基数の長さ乗 p。
struct Hash {
 struct T {
  u64 h, hr, p;
 };
 static T ti() { return {0, 0, 1}; }
 static T op(T a, T b) { return {add(mul(a.h, b.p), b.h), add(mul(b.hr, a.p), a.hr), mul(a.p, b.p)}; }
 static T single(char c) {
  const u64 x= u64((unsigned char)c);
  return {x, x, base()};
 }
};
}
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, q;
 cin >> n >> q;
 string s;
 cin >> s;
 SegmentTree<Hash> seg(n, [&](int i) { return Hash::single(s[i]); });
 string out;
 out.reserve(q * 4);
 for(int i= 0; i < q; ++i) {
  int t;
  cin >> t;
  if(t == 1) {
   int x;
   char c;
   cin >> x >> c;
   seg.set(x - 1, Hash::single(c));
  } else {
   int l, r;
   cin >> l >> r;
   const int L= l - 1, R= r, half= (R - L) / 2;
   out+= seg.prod(L, L + half).h == seg.prod(R - half, R).hr ? "Yes\n" : "No\n";
  }
 }
 fwrite(out.data(), 1, out.size(), stdout);
}
