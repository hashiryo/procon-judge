#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>
#include "neo/base/core/util/alloc.hpp"
// 静的な列の区間の積。前計算 O(N α(N)) で、1 回の問いに O(α(N)) 回の op。単位元 M::ti() が要る。
// UOJ の return20071007 の「一种简单的 O(n)-O(α(n)) 静态区间半群信息查询在线算法」(2024-10-26) を写したもの。
// 列を 8 個ずつの塊に切り、塊の積の列に zkw のセグメント木 (葉 2^H 個) を置く。各節点には、アクカーマン関数の
// 段ごとに、上へ登った先までの積の組 (左からの分と右からの分) を事前計算しておく。区間は、葉から先祖までの
// O(α(N)) 本の道に分けて畳む。
namespace alpha_tree_internal {
// アクカーマン関数の表 (constexpr)。Ack[i][j] は i 段目の関数を j + 1 回 j に当てた値。
// pos[j] は長さ j の道を O(A) 個の (shift, level, count) に分けたもの。
struct AckTable {
 static constexpr int A= 3, H= 30;
 int Ack[A][H];
 std::tuple<int, int, int> pos[H][A];
 int len[H];
 constexpr AckTable() {
  for(int j= 0; j < H; ++j) Ack[0][j]= j + 1;
  for(int i= 1; i < A; ++i)
   for(int j= 0; j < H; ++j) {
    int& x= Ack[i][j]= j;
    for(int t= j + 1; t && x < H; --t) x= Ack[i - 1][x];
   }
  for(int j= 0; j < H; ++j) len[j]= 0;
  for(int j= 1; j < H; ++j) {
   int i= 1, x= A - 1, t= 0;
   while(i < j) {
    while(Ack[x][i] > j) --x;
    int k= i - 1, c= -1;
    while(Ack[x][i] <= j) i= Ack[x][i], ++c;
    pos[j][t++]= std::tuple<int, int, int>(k, x, c);
   }
   len[j]= t;
  }
 }
};
inline constexpr AckTable ack;
}  // namespace alpha_tree_internal
template <class M> class AlphaTree {
 using T= typename M::T;
 static constexpr int A= alpha_tree_internal::AckTable::A;
 static constexpr int BLK= 8;
 using P= std::pair<T, T>;
 [[gnu::always_inline]] static P op_pair(const P& x, const P& y) { return P(M::op(x.first, y.first), M::op(y.second, x.second)); }
 int n_= 0, hb_= 0;
 int m_= 0;  // 葉の数 (2^hb_)
 std::vector<T, alloc_internal::Alloc<T>> val_, pre_, suf_, zkw_;
 // 節ごとの小さな vector は 1 本あたりが小さく、2 MB 境界に寄せると確保が重くなるので、既定の確保にする。
 std::vector<std::array<std::vector<P>, A>> tog_;
public:
 AlphaTree()= default;
 explicit AlphaTree(const std::vector<T>& a): n_(int(a.size())), val_(a.begin(), a.end()), pre_(a.begin(), a.end()), suf_(a.begin(), a.end()) {
  for(int i= 1; i < n_; ++i)
   if(i % BLK) pre_[i]= M::op(pre_[i - 1], pre_[i]);
  for(int i= n_ - 1; i > 0; --i)
   if(i % BLK) suf_[i - 1]= M::op(suf_[i - 1], suf_[i]);
  if(n_ <= BLK * 2) return;
  const int nb= (n_ - 1) / BLK;  // 塊の数。塊 0 は問いに使わない (間の塊は 1 番から)。
  hb_= std::bit_width(unsigned(nb));
  m_= 1 << hb_, ++hb_;
  zkw_.assign(std::size_t(m_) << 1, M::ti());
  for(int i= 1, j= BLK; i < nb; ++i, j+= BLK) {
   T acc= val_[j];
   for(int k= 1; k < BLK; ++k) acc= M::op(acc, val_[j + k]);
   zkw_[std::size_t(i) | std::size_t(m_)]= acc;
  }
  for(int i= m_ - 1; i; --i) zkw_[std::size_t(i)]= M::op(zkw_[std::size_t(i) << 1], zkw_[std::size_t(i) << 1 | 1]);
  tog_.resize(std::size_t(m_) << 1);
  for(int h= hb_ - 2, s= 4; s <= m_; s<<= 1, --h)
   for(int x= s; x < (s << 1); ++x)
    for(int i= 0; i < A; ++i)
     for(int y= h, c= 0; (y= alpha_tree_internal::ack.Ack[i][y]) < hb_ && c < h; ++c) {
      const auto& ack= alpha_tree_internal::ack;
      tog_[std::size_t(x)][i].push_back(
       c ? op_pair(tog_[std::size_t(x)][i][0], tog_[std::size_t(x >> (ack.Ack[i][h] - h))][i][c - 1])
        : i ? op_pair(tog_[std::size_t(x)][i - 1][0], tog_[std::size_t(x >> (ack.Ack[i - 1][h] - h))][i - 1][h - 1])
        : (x & 1) ? P(M::ti(), zkw_[std::size_t(x ^ 1)])
        : P(zkw_[std::size_t(x ^ 1)], M::ti()));
     }
 }
 int size() const { return n_; }
 // 表の要素数 (値の個数)。tog_ の中身も数える。
 std::size_t memory_elems() const {
  std::size_t c= val_.size() + pre_.size() + suf_.size() + zkw_.size();
  for(auto& v: tog_) for(auto& w: v) c+= w.size() * 2;
  return c;
 }
 // [l, r) の積。0 <= l < r <= size()。
 [[gnu::always_inline]] T prod(int l, int r) const {
  const T* val= val_.data();
  int j= r - 1;
  if(l / BLK >= j / BLK) {
   T x= val[l];
   for(int i= l + 1; i <= j; ++i) x= M::op(x, val[i]);
   return x;
  }
  T le= suf_[l], ri= pre_[j];
  int li= (l / BLK) | m_, rj= (j / BLK) | m_;
  if(li + 1 < rj) {
   const int hh= std::bit_width(unsigned(li ^ rj));
   const auto& ack= alpha_tree_internal::ack;
   for(int t= 0; t < ack.len[hh]; ++t) {
    const auto& e= ack.pos[hh][t];
    const int sh= std::get<0>(e), lv= std::get<1>(e), ct= std::get<2>(e);
    le= M::op(le, tog_[std::size_t(li >> sh)][lv][ct].first);
    ri= M::op(tog_[std::size_t(rj >> sh)][lv][ct].second, ri);
   }
  }
  return M::op(le, ri);
 }
};
