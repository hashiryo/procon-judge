// https://atcoder.jp/contests/abc234/tasks/abc234_h
// 距離が K 以下の点の組を列挙する。neo の KdTree (neo/base/ds/kd/KdTree.hpp、8 分の木、葉 16 点) で、各点の球に入る点を集める。
// lib.cpp (今の Library の KDTree::enum_ball) と書き比べる。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/ds/kd/KdTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;

//  円形クエリ
signed main() {
 int N, K;
 in >> N >> K;
 vector<array<int, 2>> pt(N);
 vector<int> id(N);
 for(int i= 0; i < N; ++i) in >> pt[i][0] >> pt[i][1], id[i]= i;
 KdTree<int, 2> kd(pt, id);
 vector<pair<int, int>> ans;
 const long long r2= (long long)K * K;
 for(int i= N; i--;) {
  kd.search_ball(pt[i], r2, [&ans, i](int p) {
   if(i < p) ans.emplace_back(i + 1, p + 1);
  });
 }
 sort(ans.begin(), ans.end());
 out << ans.size() << '\n';
 for(auto [a, b]: ans) out << a << " " << b << '\n';
 return 0;
}
