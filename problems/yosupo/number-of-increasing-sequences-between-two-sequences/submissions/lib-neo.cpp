#include <algorithm>
#include <bit>
#include <cstdio>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial.hpp"
using namespace std;
// 0 <= x_0 <= ... <= x_{N-1} < M、A_i <= x_i < B_i の数を求める。
// 単調性から、A を前からの累積 max、B を後ろからの累積 min に置き換えてよい。以降の値の範囲は [A_0, B_{N-1})。
// f[i][j] = (先頭 i + 1 個を値 A_0 + j 以下で選ぶ数) とすると f[i][j] = f[i][j-1] + ([A_i <= A_0+j < B_i] ? f[i-1][j] : 0) で、
// 行 (要素) × 列 (値) の長方形を左上から順に 1 回走査すれば求まる。値の区間を 2 分割していき、丸ごと条件に入る長方形は
// 辺から辺への移し替え (二項係数との畳み込み) で飛ばす。O((N + M) log^2 (N + M))。
namespace {
using Z= ZMod<998244353>;

// lo は前からの累積 max、up は後ろからの累積 min に直してある。
struct Solver {
 int n, width, origin;
 vector<int> lo, up;
 vector<Z> rows_, cols_;
 Factorial<Z> F;

 Solver(vector<int> lower, vector<int> upper): n(int(lower.size())), lo(std::move(lower)), up(std::move(upper)) {
  for (int i= 1; i < n; ++i) lo[i]= max(lo[i], lo[i - 1]);
  for (int i= n - 2; i >= 0; --i) up[i]= min(up[i], up[i + 1]);
  origin= lo[0];
  width= up[n - 1] - lo[0];
  rows_.assign(n, Z());
  cols_.assign(max(width, 0), Z(1));
  F.ensure(n + max(width, 0));
 }

 // すべての升が条件に入る長方形で、向かいの辺 (par、長さ plen) と隣の辺 (perp、長さ qlen) から、
 // 向かいの辺の反対側の辺を作る。distance = qlen - 1。
 vector<Z> transfer(const Z* par, int plen, const Z* perp, int qlen) {
  const int distance= qlen - 1;
  vector<Z> kernel(plen), pv(par, par + plen);
  for (int i= 0; i < plen; ++i) kernel[i]= F.nCr(distance + i, distance);  // C(distance+i, i)
  vector<Z> res= convolve(pv, kernel);
  res.resize(plen);
  vector<Z> weighted(qlen), fc(distance + plen);
  for (int i= 0; i < qlen; ++i) weighted[i]= perp[i] * F.finv(distance - i);
  for (int i= 0; i < distance + plen; ++i) fc[i]= F.fact(i);
  const vector<Z> cross= convolve(weighted, fc);
  for (int i= 0; i < plen; ++i) res[i]+= cross[distance + i] * F.finv(i);
  return res;
 }
 // 小さい長方形はそのまま回す。
 void direct(int row, int row_end, int col, int col_end) {
  for (int i= row; i < row_end; ++i) {
   Z prefix= rows_[i];
   for (int j= col; j < col_end; ++j) {
    const int value= origin + j;
    if (lo[i] <= value && value < up[i]) prefix+= cols_[j];
    cols_[j]= prefix;
   }
   rows_[i]= prefix;
  }
 }
 void divide(int row, int col, int side) {
  if (row >= n || col >= width) return;
  const int height= min(side, n - row), wd= min(side, width - col);
  const int last_row= row + height - 1;
  const int first_value= origin + col, end_value= first_value + wd;
  if (lo[row] >= end_value || up[last_row] <= first_value) {
   // どの升も条件の外: 行の中の前からの和は変わらないので、列は左下の値になる。
   const Z v= rows_[last_row];
   for (int j= 0; j < wd; ++j) cols_[col + j]= v;
  } else if (min(height, wd) <= 16) {
   direct(row, row + height, col, col + wd);
  } else if (lo[last_row] <= first_value && end_value <= up[row]) {
   // どの升も条件の中: 二項係数との畳み込みで辺を移す。
   const auto bottom= transfer(cols_.data() + col, wd, rows_.data() + row, height);
   const auto right= transfer(rows_.data() + row, height, cols_.data() + col, wd);
   copy(bottom.begin(), bottom.end(), cols_.begin() + col);
   copy(right.begin(), right.end(), rows_.begin() + row);
  } else {
   const int half= side / 2;
   divide(row, col, half);
   divide(row, col + half, half);
   divide(row + half, col, half);
   divide(row + half, col + half, half);
  }
 }
};
}  // namespace

signed main() {
 int n, m;
 if (scanf("%d %d", &n, &m) != 2) return 1;
 vector<int> lower(n), upper(n);
 for (auto& x: lower) scanf("%d", &x);
 for (auto& x: upper) scanf("%d", &x);
 Solver sol(std::move(lower), std::move(upper));
 // 各要素の値の範囲が空なら 0。
 for (int i= 0; i < n; ++i)
  if (sol.lo[i] >= sol.up[i]) {
   printf("0\n");
   return 0;
  }
 if (sol.width <= 0) {
  printf("0\n");
  return 0;
 }
 sol.divide(0, 0, int(bit_ceil((unsigned)max(n, sol.width))));
 printf("%u\n", sol.cols_.back().val());
 return 0;
}
