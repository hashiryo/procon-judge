#pragma once
#include <vector>

// 愚直解。クエリごとに区間を 2 重のループで数える O((r - l)^2)。ハーネスの口 (Solver) を実装する。
// 小さい乱択の突き合わせに使う。提出ではないので submissions/ には置かない。
struct Solver {
 std::vector<int> a;
 explicit Solver(const std::vector<int> &a): a(a) {}
 long long query(int l, int r) {
  long long res= 0;
  for(int i= l; i < r; ++i)
   for(int j= i + 1; j < r; ++j) res+= a[i] > a[j];
  return res;
 }
};
