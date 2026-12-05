#pragma once
// 3 次元の半順序を、x で並べて 2 次元の Fenwick 木 (y の Fenwick の各節に z の Fenwick) で数える参照実装。
// CDQ 分割統治を使わない別の数え方で、O((N + Q) log^2 N)。期待出力もこの提出が作る。
#include <algorithm>
#include "pj.hpp"
struct Solver {
 int n, q;
 vector<array<int, 3>> pts, qs;
 vector<int> ans, ys;
 vector<vector<int>> zs, bit;
 explicit Solver(int n, const vector<array<int, 3>>& pts, const vector<array<int, 3>>& qs): n(n), q((int)qs.size()), pts(pts), qs(qs) {}
 // bit は 1 始まりで、位置 i (0 始まり) に 1 を足す。
 static void add(vector<int>& b, int i) {
  for(++i; i < (int)b.size(); i+= i & -i) ++b[i];
 }
 // [0, i) の和。
 static int prod(const vector<int>& b, int i) {
  int s= 0;
  for(; i > 0; i-= i & -i) s+= b[i];
  return s;
 }
 void run() {
  ys.resize(n);
  for(int i= 0; i < n; ++i) ys[i]= pts[i][1];
  sort(ys.begin(), ys.end()), ys.erase(unique(ys.begin(), ys.end()), ys.end());
  const int ny= (int)ys.size();
  // 点の y の順位ごとに、外側の Fenwick の節へ z を配る。
  zs.assign(ny + 1, {});
  for(const auto& p: pts) {
   const int ry= int(lower_bound(ys.begin(), ys.end(), p[1]) - ys.begin());
   for(int i= ry + 1; i <= ny; i+= i & -i) zs[i].push_back(p[2]);
  }
  bit.assign(ny + 1, {});
  for(int i= 1; i <= ny; ++i) {
   auto& v= zs[i];
   sort(v.begin(), v.end()), v.erase(unique(v.begin(), v.end()), v.end());
   bit[i].assign(v.size() + 1, 0);
  }
  vector<int> po(n), qo(q);
  for(int i= 0; i < n; ++i) po[i]= i;
  for(int i= 0; i < q; ++i) qo[i]= i;
  sort(po.begin(), po.end(), [&](int a, int b) { return pts[a][0] < pts[b][0]; });
  sort(qo.begin(), qo.end(), [&](int a, int b) { return qs[a][0] < qs[b][0]; });
  ans.assign(q, 0);
  int k= 0;
  for(int qi: qo) {
   const int X= qs[qi][0], Y= qs[qi][1], Z= qs[qi][2];
   // x <= X の点を足す。x で並べてあるので、問いごとに前に進むだけ。
   while(k < n && pts[po[k]][0] <= X) {
    const auto& p= pts[po[k]];
    const int ry= int(lower_bound(ys.begin(), ys.end(), p[1]) - ys.begin());
    for(int i= ry + 1; i <= ny; i+= i & -i) {
     const int j= int(lower_bound(zs[i].begin(), zs[i].end(), p[2]) - zs[i].begin());
     add(bit[i], j);
    }
    ++k;
   }
   // y <= Y かつ z <= Z の点を数える。
   const int iy= int(upper_bound(ys.begin(), ys.end(), Y) - ys.begin());
   int s= 0;
   for(int i= iy; i > 0; i-= i & -i) {
    const int j= int(upper_bound(zs[i].begin(), zs[i].end(), Z) - zs[i].begin());
    s+= prod(bit[i], j);
   }
   ans[qi]= s;
  }
 }
 const vector<int>& answer() const { return ans; }
};
