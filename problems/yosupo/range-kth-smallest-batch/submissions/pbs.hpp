#pragma once
// NeoLibrary の並列二分探索 (neo/base/engine/query/parallel_binary_search.hpp) で区間 k 番目を解く。
// 値の小さい方から 1 つずつ位置を Fenwick に足していき、問い i は「[l, r) に入った数が k + 1 以上」で
// 判定する。答えは、初めてその数に届く値。更新の数 t は「値の小さい方から t 種類を足した」で、答えの
// 値の順位は t - 1。計算量は O((N + Q) log N log M) で、M は値の種類数。同じ束の WaveletMatrix
// (lib-neo.hpp) が O((N + Q) log M) なので、まとめて二分する分だけ遅くなる。
#include <algorithm>
#include "pj.hpp"
#include "neo/base/ds/range/Fenwick.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
#include "neo/base/engine/query/parallel_binary_search.hpp"
struct Solver {
 int n;
 vector<int> a, ans;
 vector<array<int, 3>> qs;
 explicit Solver(int n, const vector<int>& a, const vector<array<int, 3>>& qs): n(n), a(a), qs(qs) {}
 void run() {
  vector<int> vals= a;
  sort(vals.begin(), vals.end());
  vals.erase(unique(vals.begin(), vals.end()), vals.end());
  const int m= (int)vals.size();
  // 値の順位ごとの位置。更新 t は rank t の位置を全部 Fenwick に足す。
  vector<vector<int>> pos(m);
  for(int i= 0; i < n; ++i) pos[lower_bound(vals.begin(), vals.end(), a[i]) - vals.begin()].push_back(i);
  Fenwick<monoid::Sum<int>> fw(n);
  auto init= [&]() { std::fill(fw.dat.begin(), fw.dat.end(), 0); };
  auto upd= [&](int t) {
   for(int i: pos[t]) fw.add(i, 1);
  };
  const int q= (int)qs.size();
  auto check= [&](int i) {
   const int l= qs[i][0], r= qs[i][1];
   return fw.prod(r) - fw.prod(l) >= qs[i][2] + 1;
  };
  // 答えの t は 1 以上 m 以下 (k < r - l なので、全部足せば必ず届く)。
  const vector<int> res= parallel_binary_search(q, 0, m + 1, init, upd, check);
  ans.resize(q);
  for(int i= 0; i < q; ++i) ans[i]= vals[res[i] - 1];
 }
 const vector<int>& answer() const { return ans; }
};
