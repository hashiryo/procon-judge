#pragma once
// NeoLibrary の WaveletMatrix (neo/base/ds/range/WaveletMatrix.hpp)。問いはまとめて受けるが、
// 1 問ずつ k 番目を引く。全体二分の提出 (pbs.hpp) と同じ束で比べるための、今の速い側の目印。
#include <algorithm>
#include "pj.hpp"
#include "neo/base/ds/range/WaveletMatrix.hpp"
struct Solver {
 std::vector<int> a, ans;
 std::vector<array<int, 3>> qs;
 explicit Solver(int, const vector<int>& a, const vector<array<int, 3>>& qs): a(a), qs(qs) {}
 void run() {
  WaveletMatrix<int> wm(a);
  ans.resize(qs.size());
  for(int i= 0; i < (int)qs.size(); ++i) ans[i]= wm.kth_smallest(qs[i][0], qs[i][1], qs[i][2]);
 }
 const vector<int>& answer() const { return ans; }
};
