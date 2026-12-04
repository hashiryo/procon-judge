#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>

// Static Range Inversions Query (Online)。列 a の区間 [l, r) の転倒数を、クエリを 1 つずつ受けて答える。
// 平方分割で、ブロックの幅を B、ブロックの数を m とする。次の 3 つの表を持つ。
//   P[b][v]    : [0, bB) の値が v 以下 (v は座標圧縮した順位) の個数
//   ans[bi][bj]: ブロック bi から bj まで (両端とも入る) の転倒数
//   pc[b][o][x]: ブロック b の先頭から o 個のうち、ブロックの中で小さい方から x 番目までの個数
// クエリ [l, r) は、左の端数 LP = [l, ブロックの終わり)、まるごとのブロック M、右の端数 RP = [ブロックの始まり, r)
// に分ける。inv(LP) と inv(RP) は pc、inv(M) は ans、LP と M の間と M と RP の間は P、LP と RP の間は P と pc で数える。
// どの項も要素あたり O(1) で、クエリは O(B)。構築は O(m (V + n) + n B)、記憶は O(m V + n B)。
// ここでは B = 448 にした。表は vector を並べた形で、分かりやすさを優先している。
namespace srion_ref {
using i64= long long;

class SqrtInversions {
 int n_= 0, v_= 0, b_= 0, m_= 0;
 std::vector<int> rank_;             // 座標圧縮した値
 std::vector<int> lr_;               // ブロックの中での順位
 std::vector<int> cum_;              // ブロックの中で値が a[i] 以下の個数
 std::vector<std::vector<int>> p_;   // (m + 1) 行 v_ 列
 std::vector<std::vector<std::uint16_t>> pc_;
 std::vector<std::vector<i64>> ans_;

 [[nodiscard]] int blen(int b) const { return std::min(n_, (b + 1) * b_) - b * b_; }
 [[nodiscard]] int bbeg(int b) const { return b * b_; }

 // ブロック b のオフセット [ol, orr) の転倒数。
 [[nodiscard]] i64 inv_within(int b, int ol, int orr) const {
  const auto &pc= pc_[b];
  const int L= blen(b), bs= bbeg(b);
  i64 res= 0;
  for(int o= ol + 1; o < orr; ++o) {
   const int u= cum_[bs + o];
   res+= (o - ol) - (int)(pc[(size_t)o * L + (u - 1)] - pc[(size_t)ol * L + (u - 1)]);
  }
  return res;
 }

 void build(const std::vector<int> &a) {
  n_= (int)a.size();
  std::vector<int> xs(a);
  std::sort(xs.begin(), xs.end());
  xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
  v_= (int)xs.size();
  rank_.resize(n_);
  for(int i= 0; i < n_; ++i) rank_[i]= (int)(std::lower_bound(xs.begin(), xs.end(), a[i]) - xs.begin());
  b_= 448;
  m_= (n_ + b_ - 1) / b_;
  // P[b][v] = [0, bB) で値が v 以下の個数。
  p_.assign(m_ + 1, std::vector<int>(v_, 0));
  {
   std::vector<int> hist(v_, 0);
   for(int b= 0; b <= m_; ++b) {
    if(b > 0)
     for(int i= bbeg(b - 1), e= bbeg(b - 1) + blen(b - 1); i < e; ++i) ++hist[rank_[i]];
    int s= 0;
    for(int v= 0; v < v_; ++v) s+= hist[v], p_[b][v]= s;
   }
  }
  // lr_ と cum_ と pc_。pc_ の行 o は、ブロックの先頭から o 個についての累積の個数。
  lr_.resize(n_);
  cum_.resize(n_);
  pc_.assign(m_, {});
  {
   std::vector<int> idx;
   for(int b= 0; b < m_; ++b) {
    const int bs= bbeg(b), L= blen(b);
    idx.resize(L);
    std::iota(idx.begin(), idx.end(), 0);
    std::sort(idx.begin(), idx.end(), [&](int i, int j) { return rank_[bs + i] < rank_[bs + j]; });
    for(int o= 0; o < L; ++o) lr_[bs + idx[o]]= o;
    // 同じ値の要素は同じ境目まで数える (要素ごとの順位をそのまま使うと、同じ値どうしが転倒に数えられる)。
    for(int o= 0; o < L;) {
     int e= o;
     while(e < L && rank_[bs + idx[e]] == rank_[bs + idx[o]]) ++e;
     for(int k= o; k < e; ++k) cum_[bs + idx[k]]= e;
     o= e;
    }
    auto &pc= pc_[b];
    pc.assign((size_t)(L + 1) * L, 0);
    for(int o= 1; o <= L; ++o) {
     std::copy(pc.begin() + (size_t)(o - 1) * L, pc.begin() + (size_t)(o - 1) * L + L, pc.begin() + (size_t)o * L);
     for(int x= lr_[bs + o - 1]; x < L; ++x) ++pc[(size_t)o * L + x];
    }
   }
  }
  // ans_ (ブロックの組の転倒数)。
  ans_.assign(m_, std::vector<i64>(m_, 0));
  for(int b= 0; b < m_; ++b) ans_[b][b]= inv_within(b, 0, blen(b));
  for(int bi= 0; bi < m_; ++bi) {
   for(int bj= bi + 1; bj < m_; ++bj) {
    const int bs= bbeg(bj), L= blen(bj), len= bs - bbeg(bi);
    i64 cross= 0;
    for(int j= bs; j < bs + L; ++j) {
     const int rj= rank_[j];
     cross+= len - (p_[bj][rj] - p_[bi][rj]);
    }
    ans_[bi][bj]= ans_[bi][bj - 1] + ans_[bj][bj] + cross;
   }
  }
 }

 public:
 explicit SqrtInversions(const std::vector<int> &a) { build(a); }

 // a[l, r) の転倒数。0 <= l < r <= n。
 [[nodiscard]] i64 query(int l, int r) const {
  const int bl= l / b_, br= (r - 1) / b_;
  if(bl == br) return inv_within(bl, l - bbeg(bl), r - bbeg(bl));
  const int be_l= bbeg(bl) + blen(bl), bs_r= bbeg(br);
  const int ol= l - bbeg(bl), len_lp= be_l - l, len_m= bs_r - be_l;
  i64 res= inv_within(bl, ol, be_l - bbeg(bl)) + inv_within(br, 0, r - bs_r);
  if(bl + 1 <= br - 1) res+= ans_[bl + 1][br - 1];
  const std::vector<int> &p_lo= p_[bl], &p_l1= p_[bl + 1], &p_r= p_[br];
  // LP と M の間。
  for(int i= l; i < be_l; ++i) {
   const int ri= rank_[i];
   if(ri > 0) res+= p_r[ri - 1] - p_l1[ri - 1];
  }
  // M と RP の間。
  for(int j= bs_r; j < r; ++j) {
   const int rj= rank_[j];
   res+= len_m - (p_r[rj] - p_l1[rj]);
  }
  // LP と RP の間。
  if(len_lp > 0 && r > bs_r) {
   const auto &pc= pc_[bl];
   const int L= blen(bl);
   for(int j= bs_r; j < r; ++j) {
    const int rj= rank_[j];
    const int ub= p_l1[rj] - p_lo[rj];  // ブロック bl 全体で値が a[j] 以下の個数
    const int le= ub > 0 ? (int)(pc[(size_t)L * L + (ub - 1)] - pc[(size_t)ol * L + (ub - 1)]) : 0;
    res+= len_lp - le;
   }
  }
  return res;
 }
};
}  // namespace srion_ref

struct Solver {
 srion_ref::SqrtInversions engine;
 explicit Solver(const std::vector<int> &a): engine(a) {}
 long long query(int l, int r) { return engine.query(l, r); }
};
