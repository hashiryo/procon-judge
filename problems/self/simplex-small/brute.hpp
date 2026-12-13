#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

// 愚直解 (提出ではない)。小さい LP を、実行可能な頂点を全部列挙して解く。
// 実行可能な頂点が無ければ実行不可能。実行可能で、c との内積が正になる実行可能な方向があれば非有界。
// それ以外は、実行可能な頂点のうち c^T x が最大のものが最適値。long double で解くので、整数の小さい係数を前提にする。
namespace simplex_brute_internal {
using Real = long double;

// n 元の連立一次方程式を部分ピボット付きのガウス・ジョルダンで解く。
inline bool solve_linear(int n, std::vector<std::vector<Real>> M, std::vector<Real> v, std::vector<Real> &x, Real tol) {
  for(int col= 0; col < n; ++col) {
    int p= col;
    for(int i= col + 1; i < n; ++i)
      if(std::fabs(M[i][col]) > std::fabs(M[p][col])) p= i;
    if(std::fabs(M[p][col]) <= tol) return false;
    std::swap(M[col], M[p]);
    std::swap(v[col], v[p]);
    const Real inv= 1 / M[col][col];
    for(int j= col; j < n; ++j) M[col][j]*= inv;
    v[col]*= inv;
    for(int i= 0; i < n; ++i) {
      if(i == col) continue;
      const Real f= M[i][col];
      if(f == 0) continue;
      for(int j= col; j < n; ++j) M[i][j]-= f * M[col][j];
      v[i]-= f * v[col];
    }
  }
  x= v;
  return true;
}

// rows x n の行列 (rows <= n - 1) の零空間の方向を 1 つ返す。階数が rows でなければ false。
inline bool null_direction(int n, std::vector<std::vector<Real>> M, std::vector<Real> &d, Real tol) {
  const int rows= (int)M.size();
  std::vector<int> piv(rows, -1);
  std::vector<char> is_piv(n, 0);
  int rank= 0;
  for(int col= 0; col < n && rank < rows; ++col) {
    int p= rank;
    for(int i= rank + 1; i < rows; ++i)
      if(std::fabs(M[i][col]) > std::fabs(M[p][col])) p= i;
    if(std::fabs(M[p][col]) <= tol) continue;
    std::swap(M[rank], M[p]);
    const Real inv= 1 / M[rank][col];
    for(int j= col; j < n; ++j) M[rank][j]*= inv;
    for(int i= 0; i < rows; ++i) {
      if(i == rank) continue;
      const Real f= M[i][col];
      if(f == 0) continue;
      for(int j= col; j < n; ++j) M[i][j]-= f * M[rank][j];
    }
    is_piv[col]= 1;
    piv[rank]= col;
    ++rank;
  }
  if(rank != rows) return false;
  int free_col= -1;
  for(int j= 0; j < n; ++j)
    if(!is_piv[j]) {
      free_col= j;
      break;
    }
  if(free_col < 0) return false;
  d.assign(n, 0);
  d[free_col]= 1;
  for(int i= 0; i < rank; ++i) d[piv[i]]= -M[i][free_col];
  return true;
}

struct Brute {
  int n, m;
  Real tol;
  std::vector<std::vector<Real>> rows;  // A の行と、x_j >= 0 の行 (-e_j)
  std::vector<Real> rhs;

  Brute(int n_, const std::vector<std::vector<double>> &A, const std::vector<double> &b, const std::vector<double> &c) : n(n_), m((int)b.size()) {
    Real scale= 1;
    for(const auto &row : A)
      for(double x : row) scale= std::max(scale, (Real)std::fabs(x));
    for(double x : b) scale= std::max(scale, (Real)std::fabs(x));
    for(double x : c) scale= std::max(scale, (Real)std::fabs(x));
    tol= scale * 1e-9L;
    for(int i= 0; i < m; ++i) {
      std::vector<Real> r(n);
      for(int j= 0; j < n; ++j) r[j]= A[i][j];
      rows.push_back(r);
      rhs.push_back(b[i]);
    }
    for(int j= 0; j < n; ++j) {
      std::vector<Real> r(n, 0);
      r[j]= -1;
      rows.push_back(r);
      rhs.push_back(0);
    }
  }

  // 選んだ行の組で頂点を解く。実行可能なら true で、x と目的値を返す。
  bool vertex(const std::vector<int> &sel, const std::vector<double> &c, std::vector<Real> &x, Real &val) const {
    std::vector<std::vector<Real>> M(n);
    std::vector<Real> v(n);
    for(int i= 0; i < n; ++i) M[i]= rows[sel[i]], v[i]= rhs[sel[i]];
    if(!solve_linear(n, M, v, x, tol)) return false;
    for(int j= 0; j < n; ++j)
      if(x[j] < -tol) return false;
    const int total= (int)rows.size();
    for(int i= 0; i < total; ++i) {
      Real s= 0;
      for(int j= 0; j < n; ++j) s+= rows[i][j] * x[j];
      if(s > rhs[i] + tol) return false;
    }
    val= 0;
    for(int j= 0; j < n; ++j) val+= (Real)c[j] * x[j];
    return true;
  }

  std::pair<int, Real> solve(const std::vector<double> &c) const {
    const int total= (int)rows.size();
    bool found= false;
    Real best= 0;
    std::vector<Real> x;
    std::vector<int> sel(n);
    for(int i= 0; i < n; ++i) sel[i]= i;
    for(;;) {
      Real val;
      if(vertex(sel, c, x, val) && (!found || val > best)) best= val, found= true;
      int k= n - 1;
      while(k >= 0 && sel[k] == total - n + k) --k;
      if(k < 0) break;
      ++sel[k];
      for(int i= k + 1; i < n; ++i) sel[i]= sel[i - 1] + 1;
    }
    if(!found) return {1, 0};
    // 実行可能な方向 (A d <= 0、d >= 0) のうち c^T d > 0 のものがあるか。
    const Real dir_tol= 1e-12L;
    std::vector<int> dsel(n - 1);
    for(int i= 0; i < n - 1; ++i) dsel[i]= i;
    for(;;) {
      std::vector<std::vector<Real>> M(n - 1);
      for(int i= 0; i < n - 1; ++i) M[i]= rows[dsel[i]];
      std::vector<Real> d;
      if(null_direction(n, M, d, tol)) {
        Real mx= 0;
        for(Real t : d) mx= std::max(mx, std::fabs(t));
        if(mx > 0) {
          for(Real &t : d) t/= mx;
          bool ok= true;
          for(int j= 0; j < n; ++j)
            if(d[j] < -dir_tol) ok= false;
          for(int i= 0; i < total && ok; ++i) {
            Real s= 0;
            for(int j= 0; j < n; ++j) s+= rows[i][j] * d[j];
            if(s > dir_tol) ok= false;
          }
          if(ok) {
            Real gain= 0;
            for(int j= 0; j < n; ++j) gain+= (Real)c[j] * d[j];
            if(gain > dir_tol) return {2, 0};
          }
        }
      }
      if(n == 1) break;
      int k= n - 2;
      while(k >= 0 && dsel[k] == total - (n - 1) + k) --k;
      if(k < 0) break;
      ++dsel[k];
      for(int i= k + 1; i < n - 1; ++i) dsel[i]= dsel[i - 1] + 1;
    }
    return {0, best};
  }
};
}  // namespace simplex_brute_internal

inline SimplexAnswer run(const std::vector<std::vector<double>> &A, const std::vector<double> &b, const std::vector<double> &c) {
  const int n= (int)c.size();
  if(n == 0) return {0, 0};
  simplex_brute_internal::Brute brute(n, A, b, c);
  const auto [status, value]= brute.solve(c);
  return {status, (double)value};
}
