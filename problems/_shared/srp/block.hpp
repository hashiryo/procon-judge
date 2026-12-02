#pragma once
// 塊に分ける静的な区間積の試作。名前と口は仮で、採るかどうかは未定。
// 列を B 個ずつの塊に分け、塊の中の左からの累積 pre と右からの累積 suf と、塊ごとの積の表を持つ。
// [l, r) の両端が別の塊なら、suf[l]、間の塊の表、pre[r - 1] の 3 つの積で O(1)。
// 同じ塊の中なら、その塊の B 個以下を左から走査する (結合法則だけでよい)。
// BlockSparseTable は塊の表に SparseTable を使うので、M が冪等 (op(a, a) = a) のとき使える。
// BlockDisjointSparseTable は塊の表に DisjointSparseTable を使うので、結合法則だけで使える。
// 表はどちらも値と pre と suf が n 個ずつと、塊の表が (n / B) * log(n / B) 個で、
// SparseTable と DisjointSparseTable の n log n より小さい。n = 5 * 10^5、B = 16、u32 で 7.5 MB ほど。
// 値と pre と suf は 1 本の配列に詰め、1 MB 以上は 2 MB 境界に寄せて huge page を頼む (Linux のみ)。
// M は using T と static T op(T, T) を持つ struct で渡す。
#include <algorithm>
#include <cstddef>
#include <vector>
#include "neo/base/core/util/alloc.hpp"
#include "neo/base/ds/range/DisjointSparseTable.hpp"
#include "neo/base/ds/range/SparseTable.hpp"
namespace srp {
template <class M, class BlockTable, int B> class BlockProduct {
 public:
  using element_type= typename M::T;
  static_assert((B & (B - 1)) == 0, "塊の大きさは 2 の冪にする");
  explicit BlockProduct(const std::vector<element_type>& a): n_(int(a.size())), nb_((n_ + B - 1) / B), mem_(std::size_t(n_) * 3) {
   element_type* v= mem_.data();
   element_type* pre= v + n_;
   element_type* suf= pre + n_;
   std::copy(a.begin(), a.end(), v);
   std::vector<element_type> bp(nb_);
   for(int b= 0; b < nb_; ++b) {
    const int s= b * B, e= std::min(n_, s + B);
    element_type acc= v[s];
    pre[s]= acc;
    for(int i= s + 1; i < e; ++i) acc= M::op(acc, v[i]), pre[i]= acc;
    acc= v[e - 1], suf[e - 1]= acc;
    for(int i= e - 2; i >= s; --i) acc= M::op(v[i], acc), suf[i]= acc;
    bp[b]= suf[s];
   }
   if(nb_) tab_= BlockTable(bp);
  }
  int size() const { return n_; }
  // [l, r) の積。0 <= l < r <= size()。
  [[gnu::always_inline]] element_type prod(int l, int r) const {
   const element_type* v= mem_.data();
   const int j= r - 1, bl= l / B, bj= j / B;
   if(bl == bj) {
    element_type x= v[l];
    for(int i= l + 1; i <= j; ++i) x= M::op(x, v[i]);
    return x;
   }
   // 結合法則だけでよいよう、suf[l]、間の塊の表、pre[j] の順に畳む (非可換でも順が合う)。
   element_type x= v[2 * std::size_t(n_) + l];
   if(bj - bl > 1) x= M::op(x, tab_.prod(bl + 1, bj));
   return M::op(x, v[n_ + j]);
  }
 private:
  int n_= 0, nb_= 0;
  std::vector<element_type, alloc_internal::AllocNoInit<element_type>> mem_;
  BlockTable tab_;
};
// M が冪等 (op(a, a) = a) のとき使える。名前は仮。
template <class M, int B= 16> class BlockSparseTable: public BlockProduct<M, SparseTable<M>, B> {
 public:
  using Base= BlockProduct<M, SparseTable<M>, B>;
  using Base::Base;
};
// M が結合法則だけを満たすとき使える。名前は仮。
template <class M, int B= 16> class BlockDisjointSparseTable: public BlockProduct<M, DisjointSparseTable<M>, B> {
 public:
  using Base= BlockProduct<M, DisjointSparseTable<M>, B>;
  using Base::Base;
};
}
