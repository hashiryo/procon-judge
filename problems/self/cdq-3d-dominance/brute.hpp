#pragma once
// 愚直解。問いごとに点を全部見る O(NQ)。突き合わせ専用で、提出ではない。
#include "pj.hpp"
struct Solver {
 int n, q;
 vector<array<int, 3>> pts, qs;
 vector<int> ans;
 explicit Solver(int n, const vector<array<int, 3>>& pts, const vector<array<int, 3>>& qs): n(n), q((int)qs.size()), pts(pts), qs(qs) {}
 void run() {
  ans.assign(q, 0);
  for(int i= 0; i < q; ++i)
   for(int j= 0; j < n; ++j)
    if(pts[j][0] <= qs[i][0] && pts[j][1] <= qs[i][1] && pts[j][2] <= qs[i][2]) ++ans[i];
 }
 const vector<int>& answer() const { return ans; }
};
