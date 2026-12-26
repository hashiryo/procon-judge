#pragma once
// 値ごとの位置の列 (pos_tbl_cm) で、値と位置の列の始まりを 1 つの配列に並べ、l と r の二分探索を 1 つのループで一緒に進める形。
// 番号に直すのは NeoLibrary の compress。NeoLibrary の RangeFrequency は、ここから、長い位置の列を表で狭めて AVX2 で数える形に進めたもの。
#include "pj.hpp"
#include "neo/base/core/util/compress.hpp"
#include "neo/base/core/util/mmap_alloc.hpp"
struct Solver {
 template <class V> using Vec= vector<V, alloc_internal::MmapAllocNoInit<V, size_t(1) << 19>>;
 struct Value {
  int x, from;
 };
 int n, k= 0, sh= 0;
 Vec<Value> val;
 Vec<int> pos;
 vector<int> top;
 template <class V> [[gnu::always_inline]] static V pick(bool c, V a, V b) {
#ifdef __clang__
  return __builtin_unpredictable(c) ? a : b;
#else
  return c ? a : b;
#endif
 }
 explicit Solver(vector<int> a): n(a.size()) {
  if(!n) return;
  const vector<int> xs= compress(a);
  k= xs.size(), val.resize(k + 1), pos.resize(n);
  for(int i= 0; i < k; ++i) val[i]= {xs[i], 0};
  val[k]= {0, 0};
  for(int i: a) ++val[i + 1].from;
  for(int i= 1; i < k; ++i) val[i + 1].from+= val[i].from;
  for(int i= 0; i < n; ++i) pos[val[a[i]].from++]= i;
  for(int i= k; i > 0; --i) val[i].from= val[i - 1].from;
  val[0].from= 0;
  const unsigned d= unsigned(xs[k - 1]) - unsigned(xs[0]);
  while((d >> sh) >> 16) ++sh;
  top.resize((d >> sh) + 2);
  for(int x: xs) ++top[((unsigned(x) - unsigned(xs[0])) >> sh) + 1];
  for(size_t b= 1; b < top.size(); ++b) top[b]+= top[b - 1];
 }
 int freq(int l, int r, int x) const {
  if(!k || x < val[0].x || val[k - 1].x < x) return 0;
  const size_t t= (unsigned(x) - unsigned(val[0].x)) >> sh;
  int i= top[t], c= top[t + 1] - i;
  if(!c) return 0;
  for(; c > 1; c-= c / 2) i= pick(!(x < val[i + c / 2].x), i + c / 2, i);
  if(val[i].x != x) return 0;
  const int *const p= pos.data() + val[i].from, *a= p, *b= p;
  for(int m= val[i + 1].from - val[i].from; m > 1; m-= m / 2) {
   const int h= m / 2;
   a= pick(a[h] < l, a + h, a), b= pick(b[h] < r, b + h, b);
  }
  return int(b - a) + (*b < r) - (*a < l);
 }
};
