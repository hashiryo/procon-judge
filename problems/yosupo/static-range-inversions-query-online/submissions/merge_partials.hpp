#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

// Static Range Inversions Query (Online) の (b) の 2 つ目。packed.hpp から、ブロックの中の累積の個数の表
// pc (n B 個) を捨てた形。代わりに、次のものだけを持つ。
//   P[b][v]    : [0, bB) の値が v 以下 (v は座標圧縮した順位) の個数 (16 bit + 1 bit に詰める)
//   ans[bi][bj]: ブロック bi から bj まで (両端とも入る) の転倒数
//   pref[i]    : ブロックの先頭から i までの転倒数、suff[i]: i からブロックの終わりまでの転倒数
// クエリの LP = [l, ブロックの終わり) と RP = [ブロックの始まり, r) は、それぞれ接尾辞と接頭辞なので
// suff と pref で O(1) に引ける。同じブロックに収まるクエリと、LP と RP の間の組は、値の順に並べた列を
// マージして数える。記憶は O(m V) で、n = 10^5 では 70 MB ほど。(a) の 190 MB より軽いが、問いは遅い。
namespace srion_merge_partials {
using i64= long long;

class MergePartials {
 static constexpr int kB= 320;
 int n_= 0, v_= 0, w_= 0, m_= 0;
 std::vector<int> rank_;                 // 座標圧縮した値
 std::vector<std::uint16_t> p_lo_;
 std::vector<std::uint64_t> p_hi_;
 std::vector<int> pref_;                 // ブロックごとに (L + 1) 個。先頭から o 個の転倒数
 std::vector<int> suff_;                 // ブロックごとに (L + 1) 個。o から終わりまでの転倒数
 std::vector<int> off_;                  // ブロックごとの pref_ と suff_ の先頭
 std::vector<i64> ans_;
 std::vector<i64> binv_;

 [[nodiscard]] int blen(int b) const { return std::min(n_, (b + 1) * kB) - b * kB; }
 [[nodiscard]] int bbeg(int b) const { return b * kB; }

 // P[b][v] を引く。行の先頭を先に取っておき、そこからの添字で引く。
 [[gnu::always_inline]] static int get(const std::uint16_t *lo, const std::uint64_t *hi, int v) {
  return (int)lo[v] + ((hi[v >> 6] >> (v & 63) & 1ull) ? 0x10000 : 0);
 }

 // 区間 [l, r) の転倒数を、マージソートで数える (区間が短いときだけ使う)。
 [[nodiscard]] i64 inv_by_merge(int l, int r) const {
  const int m= r - l;
  if(m <= 1) return 0;
  int a[kB], b[kB];
  for(int k= 0; k < m; ++k) a[k]= rank_[l + k];
  i64 res= 0;
  for(int width= 1; width < m; width<<= 1) {
   for(int lo= 0; lo < m; lo+= 2 * width) {
    const int mid= std::min(lo + width, m), hi= std::min(lo + 2 * width, m);
    int i= lo, j= mid, k= lo;
    while(i < mid && j < hi) {
     if(a[i] <= a[j]) b[k++]= a[i++];
     else res+= mid - i, b[k++]= a[j++];
    }
    while(i < mid) b[k++]= a[i++];
    while(j < hi) b[k++]= a[j++];
   }
   std::copy(b, b + m, a);
  }
  return res;
 }

 // LP = [l, be) と RP = [bs, r) の間の転倒の組を、値の順に並べてマージして数える。
 [[nodiscard]] i64 cross_partials(int l, int be, int bs, int r) const {
  const int al= be - l, bl= r - bs;
  if(al <= 0 || bl <= 0) return 0;
  int a[kB], b[kB];
  for(int k= 0; k < al; ++k) a[k]= rank_[l + k];
  for(int k= 0; k < bl; ++k) b[k]= rank_[bs + k];
  std::sort(a, a + al);
  std::sort(b, b + bl);
  i64 res= 0;
  int p= 0;
  for(int k= 0; k < bl; ++k) {
   while(p < al && a[p] <= b[k]) ++p;
   res+= al - p;
  }
  return res;
 }

 void build(const std::vector<int> &a) {
  n_= (int)a.size();
  std::vector<int> xs(a);
  std::sort(xs.begin(), xs.end());
  xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
  v_= (int)xs.size();
  w_= (v_ + 63) / 64;
  rank_.resize(n_);
  for(int i= 0; i < n_; ++i) rank_[i]= (int)(std::lower_bound(xs.begin(), xs.end(), a[i]) - xs.begin());
  m_= (n_ + kB - 1) / kB;
  // P (16 bit + 1 bit)。
  p_lo_.assign((size_t)(m_ + 1) * v_, 0);
  p_hi_.assign((size_t)(m_ + 1) * w_, 0);
  {
   std::vector<int> hist(v_, 0);
   for(int b= 0; b <= m_; ++b) {
    if(b > 0)
     for(int i= bbeg(b - 1), e= bbeg(b - 1) + blen(b - 1); i < e; ++i) ++hist[rank_[i]];
    std::uint16_t *lo= p_lo_.data() + (size_t)b * v_;
    std::uint64_t *hi= p_hi_.data() + (size_t)b * w_;
    int s= 0;
    for(int v= 0; v < v_; ++v) {
     s+= hist[v];
     lo[v]= (std::uint16_t)(s & 0xffff);
     if(s >= 0x10000) hi[v >> 6]|= 1ull << (v & 63);
    }
   }
  }
  // pref と suff。ブロックの中で値を詰めて、Fenwick で数える。ブロックの終わりの値と次のブロックの
  // 先頭の値は意味が違うので、ブロックごとに別の場所へ置く。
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
    auto add= [&](int i) { for(++i; i <= K; i+= i & -i) ++fw[i]; };
    auto count= [&](int i) {  // [0, i) の個数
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
  // ブロックごとの転倒数と、ブロックの組の転倒数。
  binv_.resize(m_);
  for(int b= 0; b < m_; ++b) binv_[b]= pref_[off_[b] + blen(b)];
  ans_.assign((size_t)m_ * m_, 0);
  for(int bi= 0; bi < m_; ++bi) {
   ans_[(size_t)bi * m_ + bi]= binv_[bi];
   const std::uint16_t *lo_i= p_lo_.data() + (size_t)bi * v_;
   const std::uint64_t *hi_i= p_hi_.data() + (size_t)bi * w_;
   for(int bj= bi + 1; bj < m_; ++bj) {
    const int bs= bbeg(bj), L= blen(bj), len= bs - bbeg(bi);
    const std::uint16_t *lo_j= p_lo_.data() + (size_t)bj * v_;
    const std::uint64_t *hi_j= p_hi_.data() + (size_t)bj * w_;
    i64 cross= 0;
    for(int j= bs; j < bs + L; ++j) {
     const int rj= rank_[j];
     cross+= len - (get(lo_j, hi_j, rj) - get(lo_i, hi_i, rj));
    }
    ans_[(size_t)bi * m_ + bj]= ans_[(size_t)bi * m_ + bj - 1] + binv_[bj] + cross;
   }
  }
 }

 public:
 explicit MergePartials(const std::vector<int> &a) { build(a); }

 // a[l, r) の転倒数。0 <= l < r <= n。
 [[nodiscard]] i64 query(int l, int r) const {
  const int bl= l / kB, br= (r - 1) / kB;
  if(bl == br) return inv_by_merge(l, r);
  const int be_l= bbeg(bl) + blen(bl), bs_r= bbeg(br);
  const int len_m= bs_r - be_l;
  i64 res= suff_[off_[bl] + (l - bbeg(bl))] + pref_[off_[br] + (r - bs_r)];
  if(bl + 1 <= br - 1) res+= ans_[(size_t)(bl + 1) * m_ + (br - 1)];
  const std::uint16_t *lo_1= p_lo_.data() + (size_t)(bl + 1) * v_, *lo_2= p_lo_.data() + (size_t)br * v_;
  const std::uint64_t *hi_1= p_hi_.data() + (size_t)(bl + 1) * w_, *hi_2= p_hi_.data() + (size_t)br * w_;
  for(int i= l; i < be_l; ++i) {
   const int ri= rank_[i];
   if(ri > 0) res+= get(lo_2, hi_2, ri - 1) - get(lo_1, hi_1, ri - 1);
  }
  for(int j= bs_r; j < r; ++j) {
   const int rj= rank_[j];
   res+= len_m - (get(lo_2, hi_2, rj) - get(lo_1, hi_1, rj));
  }
  res+= cross_partials(l, be_l, bs_r, r);
  return res;
 }
};
}  // namespace srion_merge_partials

struct Solver {
 srion_merge_partials::MergePartials engine;
 explicit Solver(const std::vector<int> &a): engine(a) {}
 long long query(int l, int r) { return engine.query(l, r); }
};
