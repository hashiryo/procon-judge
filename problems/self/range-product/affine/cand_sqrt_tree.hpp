#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <vector>
#include "neo/base/core/util/alloc.hpp"
// 静的な列の区間の積 (Sqrt Tree)。結合法則だけで使える (非可換でもよい)。前計算 O(N log log N)、問い O(1) (op 2 回)。
// 列を 8 個ずつの塊に切り、その塊をさらに 8 個ずつ (= 64 個ずつ) に切り、と、塊の大きさを 2 乗していく。
// 段 k は、大きさ SZ[k] の塊の中の前置き pre と後置き suf と、SZ[k] 個の塊のあいだの総積 bt を持つ。
// 問い [l, r) は、l と r - 1 が同じ 8 個の塊なら走査し、そうでなければ両者がはじめて別の塊になる段 k で
// suf[l] ⊗ bt(間の塊) ⊗ pre[r - 1] を出す。段 k は l ^ (r - 1) の最上位 bit から決まるので分岐は 1 回。
// 段は 1 本の配列に詰める。表は 3 段で 8.5N 個ほど (N = 5 * 10^5、8 byte の値で 34 MB)。
namespace sqrt_tree_internal {
// 段の数と、段ごとの塊の大きさ。SZ[k + 1] = SZ[k]^2 で、SZ[k]^2 >= N になったら打ち切る。
inline constexpr int MAXL = 5;
}  // namespace sqrt_tree_internal
template <class M> class SqrtTree {
 using T= typename M::T;
 static constexpr int MAXL= sqrt_tree_internal::MAXL;
 int n_= 0, nl_= 0;
 int sz_[MAXL]= {};
 std::size_t off_[MAXL]= {}, boff_[MAXL]= {};
 std::vector<T, alloc_internal::Alloc<T>> tab_, bt_;
 // l ^ (r - 1) の最上位 bit t から段の番号を引く。SZ[k] = 8^(2^k) = 2^(3 * 2^k) なので、
 // 3 * 2^k <= t を満たす最大の k。t < 3 は 8 個の塊の中。
 [[gnu::always_inline]] static int layer_of(int t) {
  int k= 0;
  while((3 << (k + 1)) <= t) ++k;
  return k;
 }
 [[gnu::always_inline]] const T* row(int k) const { return tab_.data() + off_[k]; }
public:
 SqrtTree()= default;
 explicit SqrtTree(const std::vector<T>& a): n_(int(a.size())) {
  if(!n_) return;
  if(n_ > 8) {
   sz_[0]= 8, nl_= 1;
   while(sz_[nl_ - 1] * sz_[nl_ - 1] < n_) sz_[nl_]= sz_[nl_ - 1] * sz_[nl_ - 1], ++nl_;
  }
  // 区間の長さで決まる段は nl_ 段まで。問いは nl_ - 1 段までしか引かない (t < 3 * 2^(nl_ - 1))。
  std::size_t tot= std::size_t(n_), btot= 0;
  for(int k= 0; k < nl_; ++k) {
   off_[k]= tot, tot+= std::size_t(n_) * 2;
   const int S= sz_[k], nb= n_ / S;
   std::size_t cnt= 0;
   for(int g= 0; g < nb; g+= S) {
    const int e= std::min(nb, g + S);
    cnt+= std::size_t(e - g) * (e - g + 1) / 2;
   }
   boff_[k]= btot, btot+= cnt;
  }
  tab_.resize(tot), bt_.resize(btot);
  std::copy(a.begin(), a.end(), tab_.begin());
  for(int k= 0; k < nl_; ++k) {
   T* pre= tab_.data() + off_[k];
   T* suf= pre + n_;
   std::copy(a.begin(), a.end(), pre);
   for(int i= 1; i < n_; ++i)
    if(i % sz_[k]) pre[i]= M::op(pre[i - 1], pre[i]);
   std::copy(a.begin(), a.end(), suf);
   for(int i= n_ - 1; i > 0; --i)
    if(i % sz_[k]) suf[i - 1]= M::op(suf[i - 1], suf[i]);
   const int S= sz_[k], nb= n_ / S;
   T* bt= bt_.data() + boff_[k];
   std::size_t at= 0;
   for(int g= 0; g < nb; g+= S) {
    const int e= std::min(nb, g + S);
    for(int r= g; r < e; ++r) {
     T acc= suf[std::size_t(r) * S];
     bt[at++]= acc;
     for(int l= r - 1; l >= g; --l) acc= M::op(suf[std::size_t(l) * S], acc), bt[at++]= acc;
    }
   }
  }
 }
 int size() const { return n_; }
 // 表の要素数 (値の個数)。
 std::size_t memory_elems() const { return tab_.size() + bt_.size(); }
 // [l, r) の積。0 <= l < r <= size()。
 [[gnu::always_inline]] T prod(int l, int r) const {
  const int j= r - 1;
  const T* raw= tab_.data();
  if(l == j) return raw[l];
  const int t= std::bit_width(unsigned(l ^ j)) - 1;
  if(t < 3 || !nl_) {
   T x= raw[l];
   for(int i= l + 1; i <= j; ++i) x= M::op(x, raw[i]);
   return x;
  }
  int k= layer_of(t);
  if(k >= nl_) k= nl_ - 1;
  const int S= sz_[k], bl= l / S, br= j / S;
  const T* pre= row(k);
  const T* suf= pre + n_;
  T x= suf[l];
  if(bl + 1 != br) {
   const int a= bl + 1, b= br - 1;
   const int g= a / S, a2= a - g * S, b2= b - g * S;
   const std::size_t idx= std::size_t(g) * (std::size_t(S) * (S + 1) / 2) + std::size_t(b2) * (b2 + 1) / 2 + std::size_t(b2 - a2);
   x= M::op(x, bt_[boff_[k] + idx]);
  }
  return M::op(x, pre[j]);
 }
};
