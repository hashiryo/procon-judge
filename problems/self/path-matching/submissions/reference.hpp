#pragma once
// 手書きの参照実装。部分配列を、株価の頂点重みつきパスのマッチングに帰着させる。
// 累積和 P (P_0 = 0、P_{i+1} = P_i + a_i) で、道の辺の重みは (-a_0, 0, -a_1, 0, ..., -a_{n-1}) になる。
// いまの列で隣り合う 2 つのうち値が最大のものを選び、両隣と合わせて 1 つに戻す操作を n 回くり返す。
// n - k 回の累積和 + sum(a) が、交わらない k 個の部分配列の和の最大になる。
// 優先度付きキュー (遅延削除) と双方向連結リストで O(n log n)。
#include <queue>
#include <vector>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 void run() {
  if (n == 0) {
   ans = 0;
   return;
  }
  const int m = 2 * n - 1;
  vector<long long> val(m, 0);
  for (int i = 0; i < n; ++i) val[2 * i] = -a[i];
  vector<int> prv(m), nxt(m);
  vector<char> alive(m, 1);
  for (int i = 0; i < m; ++i) prv[i] = i - 1, nxt[i] = i + 1;
  nxt[m - 1] = -1;
  priority_queue<pair<long long, int>> pq;
  for (int i = 0; i < m; ++i) pq.push({val[i], i});
  long long g = 0;
  for (int t = 1; t <= n - k; ++t) {
   while (!alive[pq.top().second]) pq.pop();
   const long long v = pq.top().first;
   const int i = pq.top().second;
   pq.pop();
   g += v;
   const int l = prv[i], r = nxt[i];
   if (l < 0 && r < 0) {
    alive[i] = 0;
   } else if (l < 0) {
    alive[i] = 0, alive[r] = 0;
    if (nxt[r] >= 0) prv[nxt[r]] = -1;
   } else if (r < 0) {
    alive[i] = 0, alive[l] = 0;
    if (prv[l] >= 0) nxt[prv[l]] = -1;
   } else {
    val[i] = val[l] + val[r] - v;
    alive[l] = 0, alive[r] = 0;
    const int ll = prv[l], rr = nxt[r];
    prv[i] = ll, nxt[i] = rr;
    if (ll >= 0) nxt[ll] = i;
    if (rr >= 0) prv[rr] = i;
    pq.push({val[i], i});
   }
  }
  long long sum = 0;
  for (long long x : a) sum += x;
  ans = g + sum;
 }
 long long answer() const { return ans; }
};
