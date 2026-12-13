#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

// 参照実装 (提出でもある)。単体法を、1 つの人工変数を共有する詰めたタブロー (辞書形式) で解く。
// 入る列は被約費用がいちばん大きい列 (Dantzig の規則)、出る行は比の最小 (同じ比なら基底変数の添字の小さいほう)。
// NeoLibrary の simplex (2 段階法、行ごとの人工変数、Bland の規則) とは、タブローの持ち方と pivot の選び方が違う。
namespace simplex_reference_internal {
using Real = long double;

struct Solver {
  int m, n;
  Real eps;
  // 行 i は x_{basis[i]} = d[i][n + 1] - Σ_j d[i][j] x_{label[j]}。
  // 行 m が目的関数 z、行 m + 1 が第 1 段階の目的関数。列 n は人工変数、列 n + 1 は右辺。
  std::vector<std::vector<Real>> d;
  std::vector<int> basis, label;

  Solver(const std::vector<std::vector<double>> &A, const std::vector<double> &b, const std::vector<double> &c) : m((int)b.size()), n((int)c.size()) {
    Real scale= 1;
    for(const auto &row : A)
      for(double x : row) scale= std::max(scale, (Real)std::fabs(x));
    for(double x : b) scale= std::max(scale, (Real)std::fabs(x));
    for(double x : c) scale= std::max(scale, (Real)std::fabs(x));
    // 環境によらず同じ値にする (arm では long double が double なので、機械イプシロンは double のものを使う)。
    eps= std::sqrt((Real)std::numeric_limits<double>::epsilon()) * scale;
    d.assign(m + 2, std::vector<Real>(n + 2, 0));
    basis.resize(m), label.resize(n + 1);
    for(int i= 0; i < m; ++i) {
      for(int j= 0; j < n; ++j) d[i][j]= A[i][j];
      d[i][n]= -1;  // スラック s_i = b_i - A_i x + a
      d[i][n + 1]= b[i];
      basis[i]= n + i;
    }
    for(int j= 0; j < n; ++j) label[j]= j, d[m][j]= -c[j];
    label[n]= n + m;  // 人工変数
    d[m + 1][n]= 1;   // 第 1 段階は -a を最大化する
  }

  void pivot(int r, int s) {
    const Real inv= 1 / d[r][s];
    for(int i= 0; i < m + 2; ++i) {
      if(i == r) continue;
      const Real f= d[i][s] * inv;
      if(f == 0) continue;
      for(int j= 0; j <= n + 1; ++j) {
        if(j == s) continue;
        d[i][j]-= f * d[r][j];
      }
    }
    for(int j= 0; j <= n + 1; ++j) {
      if(j == s) continue;
      d[r][j]*= inv;
    }
    for(int i= 0; i < m + 2; ++i) {
      if(i == r) continue;
      d[i][s]*= -inv;
    }
    d[r][s]= inv;
    std::swap(basis[r], label[s]);
  }

  // 目的関数の行 row で単体法を回す。allow_artificial が false なら人工変数の列は入らせない。
  bool run(int row, bool allow_artificial) {
    for(;;) {
      int s= -1;
      for(int j= 0; j <= n; ++j) {
        if(!allow_artificial && label[j] == n + m) continue;
        if(s < 0 || d[row][j] < d[row][s] || (d[row][j] == d[row][s] && label[j] < label[s])) s= j;
      }
      if(d[row][s] >= -eps) return true;
      int r= -1;
      for(int i= 0; i < m; ++i) {
        if(d[i][s] <= eps) continue;
        if(r < 0) {
          r= i;
          continue;
        }
        const Real ri= d[i][n + 1] / d[i][s], rr= d[r][n + 1] / d[r][s];
        if(ri < rr || (ri == rr && basis[i] < basis[r])) r= i;
      }
      if(r < 0) return false;
      pivot(r, s);
    }
  }

  std::pair<int, Real> solve(std::vector<Real> &x) {
    int r= 0;
    for(int i= 1; i < m; ++i)
      if(d[i][n + 1] < d[r][n + 1]) r= i;
    if(d[r][n + 1] < -eps) {
      // 右辺がいちばん小さい行のスラックと人工変数を入れ替えて、実行可能な基底にする。
      pivot(r, n);
      if(!run(m + 1, true) || d[m + 1][n + 1] < -eps) return {1, 0};
      // 値 0 の人工変数を基底から追い出す。pivot できる列が無ければ、その行は冗長なので消す。
      for(int i= 0; i < m;) {
        if(basis[i] != n + m) {
          ++i;
          continue;
        }
        d[i][n + 1]= 0;
        int s= -1;
        Real best= eps;
        for(int j= 0; j <= n; ++j) {
          if(label[j] == n + m) continue;
          if(std::fabs(d[i][j]) > best) best= std::fabs(d[i][j]), s= j;
        }
        if(s < 0) {
          d.erase(d.begin() + i);
          basis.erase(basis.begin() + i);
          --m;
          continue;
        }
        pivot(i, s);
        ++i;
      }
    }
    if(!run(m, false)) return {2, 0};
    x.assign(n, 0);
    for(int i= 0; i < m; ++i)
      if(basis[i] < n) {
        Real v= d[i][n + 1];
        if(v < 0 && v > -eps) v= 0;
        x[basis[i]]= v;
      }
    return {0, d[m][n + 1]};
  }
};
}  // namespace simplex_reference_internal

inline SimplexAnswer run(const std::vector<std::vector<double>> &A, const std::vector<double> &b, const std::vector<double> &c) {
  simplex_reference_internal::Solver solver(A, b, c);
  std::vector<simplex_reference_internal::Real> x;
  const auto [status, value]= solver.solve(x);
  return {status, (double)value};
}
