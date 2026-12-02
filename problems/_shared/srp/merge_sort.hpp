#pragma once
// 多重集合の汎用の道の試作。節ごとに整列した列を持つマージソート木で、count_less と kth を WaveletMatrix と同じ答えで返す。
// 速さは比べない (口と答えの確認だけ)。重み付きは無い。
// view の口は srp::MultisetView に合わせてある。
#include <algorithm>
#include <cstddef>
#include <vector>
namespace srp {
template <class Value> class MergeSortView;
template <class Value> class MergeSortMultiset {
 public:
  explicit MergeSortMultiset(const std::vector<Value>& a): n_(int(a.size())), sorted_(a) {
   std::sort(sorted_.begin(), sorted_.end());
   m_= 1;
   while(m_ < n_) m_<<= 1;
   node_.resize(std::size_t(2) * m_);
   for(int i= 0; i < n_; ++i) node_[m_ + i]= {a[i]};
   for(int i= m_ - 1; i >= 1; --i) {
    const std::vector<Value>& x= node_[std::size_t(2) * i];
    const std::vector<Value>& y= node_[std::size_t(2) * i + 1];
    node_[i].resize(x.size() + y.size());
    std::merge(x.begin(), x.end(), y.begin(), y.end(), node_[i].begin());
   }
  }
  int size() const { return n_; }
  [[gnu::always_inline]] MergeSortView<Value> range(int l, int r) const { return MergeSortView<Value>(this, l, r); }
  int count_less(int l, int r, Value x) const { return count_bound(l, r, x, false); }
  int count_le(int l, int r, Value x) const { return count_bound(l, r, x, true); }
  // [l, r) の小さい方から k 番目。値の列を二分探索し、x 以下の数が k + 1 個以上になる最初の x を返す。
  Value kth(int l, int r, int k) const {
   int lo= 0, hi= n_;
   while(lo < hi) {
    const int mid= (lo + hi) / 2;
    if(count_le(l, r, sorted_[mid]) > k) hi= mid;
    else lo= mid + 1;
   }
   return sorted_[lo];
  }
 private:
  int count_bound(int l, int r, Value x, bool le) const {
   int c= 0;
   for(l+= m_, r+= m_; l < r; l>>= 1, r>>= 1) {
    if(l & 1) c+= bound(node_[l], x, le), ++l;
    if(r & 1) --r, c+= bound(node_[r], x, le);
   }
   return c;
  }
  static int bound(const std::vector<Value>& v, Value x, bool le) {
   return int(le ? std::upper_bound(v.begin(), v.end(), x) - v.begin() : std::lower_bound(v.begin(), v.end(), x) - v.begin());
  }
  int n_= 0, m_= 1;
  std::vector<Value> sorted_;
  std::vector<std::vector<Value>> node_;
};
template <class Value> class MergeSortView {
 public:
  MergeSortView(const MergeSortMultiset<Value>* t, int l, int r): t(t), l(l), r(r) {}
  [[gnu::always_inline]] int count_less(Value x) const { return t->count_less(l, r, x); }
  [[gnu::always_inline]] int count_le(Value x) const { return t->count_le(l, r, x); }
  [[gnu::always_inline]] int count(Value x) const { return t->count_le(l, r, x) - t->count_less(l, r, x); }
  [[gnu::always_inline]] Value kth(int k) const { return t->kth(l, r, k); }
 private:
  const MergeSortMultiset<Value>* t;
  int l, r;
};
}
