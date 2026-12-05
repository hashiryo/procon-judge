#pragma once
// CDQ 分割統治を枠組みを使わずに書いたもの。lib-neo.hpp と同じ数え方で、枠組み (neo/base/engine/query/
// cdq.hpp) の分の費用を見る。再帰の順は左、右、またぎ。
#include <algorithm>
#include "pj.hpp"
#include "neo/base/ds/range/Fenwick.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
struct Solver {
 struct Ev {
  int x, y, z, kind, id;  // kind 0: 点、kind 1: 問い (id は問いの番号)
 };
 int n, q;
 vector<array<int, 3>> pts, qs;
 vector<int> ans, zs, lpts, rqry, lz;
 vector<Ev> ev;
 Fenwick<monoid::Sum<int>> fw{0};
 explicit Solver(int n, const vector<array<int, 3>>& pts, const vector<array<int, 3>>& qs): n(n), q((int)qs.size()), pts(pts), qs(qs) {}
 void run() {
  zs.resize(n);
  for(int i= 0; i < n; ++i) zs[i]= pts[i][2];
  sort(zs.begin(), zs.end()), zs.erase(unique(zs.begin(), zs.end()), zs.end());
  ev.clear(), ev.reserve(n + q);
  for(const auto& p: pts) ev.push_back({p[0], p[1], p[2], 0, -1});
  for(int i= 0; i < q; ++i) ev.push_back({qs[i][0], qs[i][1], qs[i][2], 1, i});
  sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.x != b.x ? a.x < b.x : a.kind < b.kind; });
  ans.assign(q, 0);
  fw= Fenwick<monoid::Sum<int>>((int)zs.size());
  auto cross= [&](int l, int m, int r) {
   lpts.clear(), rqry.clear(), lz.clear();
   for(int i= l; i < m; ++i)
    if(ev[i].kind == 0) lpts.push_back(i);
   for(int i= m; i < r; ++i)
    if(ev[i].kind == 1) rqry.push_back(i);
   if(lpts.empty() || rqry.empty()) return;
   auto by_y= [&](int a, int b) { return ev[a].y < ev[b].y; };
   sort(lpts.begin(), lpts.end(), by_y), sort(rqry.begin(), rqry.end(), by_y);
   int k= 0;
   for(int j: rqry) {
    while(k < (int)lpts.size() && ev[lpts[k]].y <= ev[j].y) {
     const int zr= int(lower_bound(zs.begin(), zs.end(), ev[lpts[k]].z) - zs.begin());
     fw.add(zr, 1), lz.push_back(zr), ++k;
    }
    ans[ev[j].id]+= fw.prod(int(upper_bound(zs.begin(), zs.end(), ev[j].z) - zs.begin()));
   }
   for(int t= 0; t < k; ++t) fw.add(lz[t], -1);
  };
  auto rec= [&](auto&& self, int l, int r) -> void {
   if(r - l < 2) return;
   const int m= l + (r - l) / 2;
   self(self, l, m);
   self(self, m, r);
   cross(l, m, r);
  };
  rec(rec, 0, (int)ev.size());
 }
 const vector<int>& answer() const { return ans; }
};
