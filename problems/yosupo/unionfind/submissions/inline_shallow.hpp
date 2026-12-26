#pragma once
// 根と、親が根の頂点は、その場で (呼び出しも書き込みもせずに) 返し、深い頂点だけ別の関数で経路を縮める形。
// NeoLibrary の UnionFind は再帰の find なので、浅い頂点でも関数の呼び出しが残る。
#include "../common.hpp"
struct Solver {
 vector<int> p;
 explicit Solver(int n): p(n, -1) {}
 [[gnu::always_inline]] int find(int x) {
  const int q= p[x];
  if(q < 0) return x;
  if(p[q] < 0) return q;
  return deep(x);
 }
 [[gnu::noinline]] int deep(int x) {
  int r= p[x];
  while(p[r] >= 0) r= p[r];
  for(int q; (q= p[x]) != r; x= q) p[x]= r;
  return r;
 }
 void unite(int a, int b) {
  a= find(a), b= find(b);
  if(a == b) return;
  if(p[a] > p[b]) swap(a, b);
  p[a]+= p[b], p[b]= a;
 }
 bool same(int a, int b) { return find(a) == find(b); }
};
