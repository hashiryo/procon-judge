#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>
// Static Range Inversions Query (Online) の (a)。平方分割で、次の 4 つの表を持つ。
//   P[b][v]    : [0, bB) の値が v 以下 (v は座標圧縮した順位) の個数
//   ans[bi][bj]: ブロック bi から bj まで (両端とも入る) の転倒数
//   pc[b][o][x]: ブロック b の先頭から o 個のうち、ブロックの中で小さい方から x 番目までの個数
//   pref, suff : ブロックの先頭から o 個、o 個からブロックの終わりまでの転倒数
// クエリ [l, r) は、左の端数 LP、まるごとのブロック M、右の端数 RP に分ける。LP はブロックの接尾辞、RP は
// 接頭辞なので、inv(LP) と inv(RP) は suff と pref で O(1)。inv(M) は ans、LP と M の間と M と RP の間は P、
// LP と RP の間は P と pc で数える。どの項も要素あたり O(1) で、クエリは O(B)。
// 構築は O(m (V + n) + n B)、記憶は O(m V + n B)。表はすべて 1 本の配列に平らに置く。
// reference.hpp との違いは、ブロックの幅 (ここは 320)、接尾辞と接頭辞の転倒数を持つこと、表の持ち方
// (平らな配列、pc は 16 bit) です。
namespace srion_blocks {
using i64= long long;
class Blocks {
 int n_= 0, v_= 0, b_= 0, m_= 0;
 std::vector<int> rank_;          // 座標圧縮した値
 std::vector<int> lr_;            // ブロックの中での順位
 std::vector<int> cum_;           // ブロックの中で値が a[i] 以下の個数
 std::vector<int> p_;             // (m + 1) * v_
 std::vector<std::uint16_t> pc_;  // ブロックごとに (L + 1) * L を並べる
 std::vector<int> pc_off_;        // ブロックごとの pc_ の先頭
 std::vector<i64> ans_;           // m * m
 std::vector<i64> binv_;          // ブロックごとの転倒数
 std::vector<int> pref_;          // ブロックごとに (L + 1) 個。先頭から o 個の転倒数
 std::vector<int> suff_;          // ブロックごとに (L + 1) 個。o から終わりまでの転倒数
 std::vector<int> off_;           // ブロックごとの pref_ と suff_ の先頭
 [[nodiscard]] int blen(int b) const { return std::min(n_, (b + 1) * b_) - b * b_; }
 [[nodiscard]] int bbeg(int b) const { return b * b_; }
 // ブロック b のオフセット [ol, orr) の転倒数。
 [[nodiscard]] i64 inv_within(int b, int ol, int orr) const {
  const std::uint16_t* base= pc_.data() + pc_off_[b];
  const int L= blen(b), bs= bbeg(b);
  i64 res= 0;
  for(int o= ol + 1; o < orr; ++o) {
   const int u= cum_[bs + o];
   res+= (o - ol) - (int)(base[(size_t)o * L + (u - 1)] - base[(size_t)ol * L + (u - 1)]);
  }
  return res;
 }
 void build(const std::vector<int>& a) {
  n_= (int)a.size();
  std::vector<int> xs(a);
  std::sort(xs.begin(), xs.end());
  xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
  v_= (int)xs.size();
  rank_.resize(n_);
  for(int i= 0; i < n_; ++i) rank_[i]= (int)(std::lower_bound(xs.begin(), xs.end(), a[i]) - xs.begin());
  b_= 320;
  m_= (n_ + b_ - 1) / b_;
  // P[b][v] = [0, bB) で値が v 以下の個数。
  p_.assign((size_t)(m_ + 1) * v_, 0);
  {
   std::vector<int> hist(v_, 0);
   for(int b= 0; b <= m_; ++b) {
    if(b > 0)
     for(int i= bbeg(b - 1), e= bbeg(b - 1) + blen(b - 1); i < e; ++i) ++hist[rank_[i]];
    int* row= p_.data() + (size_t)b * v_;
    int s= 0;
    for(int v= 0; v < v_; ++v) s+= hist[v], row[v]= s;
   }
  }
  // lr_ と cum_ と pc_。pc_ の行 o は、ブロックの先頭から o 個についての累積の個数。
  lr_.resize(n_);
  cum_.resize(n_);
  pc_off_.assign(m_, 0);
  {
   size_t total= 0;
   for(int b= 0; b < m_; ++b) {
    pc_off_[b]= (int)total;
    const size_t L= (size_t)blen(b);
    total+= (L + 1) * L;
   }
   pc_.assign(total, 0);
  }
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
    std::uint16_t* base= pc_.data() + pc_off_[b];
    for(int o= 1; o <= L; ++o) {
     std::copy(base + (size_t)(o - 1) * L, base + (size_t)(o - 1) * L + L, base + (size_t)o * L);
     for(int x= lr_[bs + o - 1]; x < L; ++x) ++base[(size_t)o * L + x];
    }
   }
  }
  // pref_ と suff_。ブロックの中で値を詰めて、Fenwick で数える。
  off_.assign(m_ + 1, 0);
  for(int b= 0; b < m_; ++b) off_[b + 1]= off_[b] + blen(b) + 1;
  pref_.assign(off_[m_], 0);
  suff_.assign(off_[m_], 0);
  {
   std::vector<int> vals, fw;
   for(int b= 0; b < m_; ++b) {
    const int bs= bbeg(b), L= blen(b), of= off_[b];
    vals.assign(rank_.begin() + bs, rank_.begin() + bs + L);
    std::sort(vals.begin(), vals.end());
    vals.erase(std::unique(vals.begin(), vals.end()), vals.end());
    const int K= (int)vals.size();
    auto index= [&](int r) { return (int)(std::lower_bound(vals.begin(), vals.end(), r) - vals.begin()); };
    fw.assign(K + 1, 0);
    auto add= [&](int i) {
     for(++i; i <= K; i+= i & -i) ++fw[i];
    };
    auto count= [&](int i) {
     int s= 0;
     for(; i > 0; i-= i & -i) s+= fw[i];
     return s;
    };
    pref_[of]= 0;
    for(int o= 0; o < L; ++o) {
     const int i= index(rank_[bs + o]);
     pref_[of + o + 1]= pref_[of + o] + (o - count(i + 1));
     add(i);
    }
    std::fill(fw.begin(), fw.end(), 0);
    suff_[of + L]= 0;
    for(int o= L - 1; o >= 0; --o) {
     const int i= index(rank_[bs + o]);
     suff_[of + o]= suff_[of + o + 1] + count(i);
     add(i);
    }
   }
  }
  // ans_ (ブロックの組の転倒数)。
  binv_.resize(m_);
  for(int b= 0; b < m_; ++b) binv_[b]= pref_[off_[b] + blen(b)];
  ans_.assign((size_t)m_ * m_, 0);
  for(int bi= 0; bi < m_; ++bi) {
   ans_[(size_t)bi * m_ + bi]= binv_[bi];
   const int* p_bi= p_.data() + (size_t)bi * v_;
   for(int bj= bi + 1; bj < m_; ++bj) {
    const int bs= bbeg(bj), L= blen(bj), len= bs - bbeg(bi);
    const int* p_bj= p_.data() + (size_t)bj * v_;
    i64 cross= 0;
    for(int j= bs; j < bs + L; ++j) {
     const int rj= rank_[j];
     cross+= len - (p_bj[rj] - p_bi[rj]);
    }
    ans_[(size_t)bi * m_ + bj]= ans_[(size_t)bi * m_ + bj - 1] + binv_[bj] + cross;
   }
  }
 }
public:
 explicit Blocks(const std::vector<int>& a) { build(a); }
 // a[l, r) の転倒数。0 <= l < r <= n。
 [[nodiscard]] i64 query(int l, int r) const {
  const int bl= l / b_, br= (r - 1) / b_;
  if(bl == br) return inv_within(bl, l - bbeg(bl), r - bbeg(bl));
  const int be_l= bbeg(bl) + blen(bl), bs_r= bbeg(br);
  const int ol= l - bbeg(bl), len_lp= be_l - l, len_m= bs_r - be_l;
  i64 res= suff_[off_[bl] + ol] + pref_[off_[br] + (r - bs_r)];
  if(bl + 1 <= br - 1) res+= ans_[(size_t)(bl + 1) * m_ + (br - 1)];
  const int *p_lo= p_.data() + (size_t)bl * v_, *p_l1= p_.data() + (size_t)(bl + 1) * v_, *p_r= p_.data() + (size_t)br * v_;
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
   const std::uint16_t* base= pc_.data() + pc_off_[bl];
   const int L= blen(bl);
   for(int j= bs_r; j < r; ++j) {
    const int rj= rank_[j];
    const int ub= p_l1[rj] - p_lo[rj];  // ブロック bl 全体で値が a[j] 以下の個数
    const int le= ub > 0 ? (int)(base[(size_t)L * L + (ub - 1)] - base[(size_t)ol * L + (ub - 1)]) : 0;
    res+= len_lp - le;
   }
  }
  return res;
 }
};
}  // namespace srion_blocks
struct Solver {
 srion_blocks::Blocks engine;
 explicit Solver(const std::vector<int>& a): engine(a) {}
 long long query(int l, int r) { return engine.query(l, r); }
};
