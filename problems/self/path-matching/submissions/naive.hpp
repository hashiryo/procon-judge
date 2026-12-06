#pragma once
// 手書きの WQS 二分探索 (Alien Trick)。部分配列 1 個あたりの罰金 λ を引いた最適値を O(n) の DP で求め、
// 最適な部分配列の個数が k をまたぐ λ を二分する。f(k) (ちょうど k 個の和の最大) は k について上に凸なので使える。
// 罰金込みの値と λ * k は long long に収まらない (|λ| <= sum|a|、個数 <= n) ので __int128 で持つ。
// 同点は個数の多いほうを選び、個数が λ について広義単調減少になるようにする。
#include <vector>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 void run() {
  using i128 = __int128;
  const i128 NEG = -((i128)1 << 126);
  // λ を受け取り、(罰金込みの最大値, そのときの部分配列の個数) を返す。同点は個数の多いほう。
  auto solve = [&](long long lam) -> pair<i128, long long> {
   i128 out = 0, in = NEG;  // out: 部分配列の外, in: 部分配列の中
   long long co = 0, ci = 0;
   for (long long x : a) {
    // 前の要素までで閉じる。隣り合う部分配列は同じ位置で閉じて開き直せる。
    i128 no;
    long long noc;
    if (out > in || (out == in && co > ci)) no = out, noc = co;
    else no = in, noc = ci;
    // いまの中の部分配列を伸ばす (in + x) か、閉じた状態から新しい部分配列を始める (no + x - λ)。
    const i128 v1 = in + x, v2 = no + x - lam;
    const long long c1 = ci, c2 = noc + 1;
    i128 ni;
    long long nc;
    if (v1 > v2 || (v1 == v2 && c1 > c2)) ni = v1, nc = c1;
    else ni = v2, nc = c2;
    out = no, co = noc, in = ni, ci = nc;
   }
   if (out > in || (out == in && co > ci)) return {out, co};
   return {in, ci};
  };
  long long S = 0;
  for (long long x : a) S += (x < 0 ? -x : x);
  // λ < -(sum|a|) では全部を 1 要素ずつに分けるのが最善、λ > sum|a| では 0 個が最善。
  long long lo = -(S + 1), hi = S + 1;
  auto [vlo, klo] = solve(lo);
  auto [vhi, khi] = solve(hi);
  while (hi - lo > 1) {
   const long long mid = lo + (hi - lo) / 2;
   auto [v, c] = solve(mid);
   if (c >= k) lo = mid, vlo = v;
   else hi = mid, vhi = v;
  }
  // h(λ) + λ k はどの λ でも f(k) 以上で、k が最適になる λ でちょうど f(k) になる。二分の終わりの
  // 両端のうち、個数が k 以上の側 (lo) がそれなので、小さいほうを採る。
  const i128 x1 = vlo + (i128)lo * k, x2 = vhi + (i128)hi * k;
  ans = (long long)(x1 < x2 ? x1 : x2);
 }
 long long answer() const { return ans; }
};
