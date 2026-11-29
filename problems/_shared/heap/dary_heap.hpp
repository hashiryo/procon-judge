#pragma once
// Dijkstra 用の添字つき d 分ヒープ (decrease-key あり)。鍵は 64 bit の符号なし整数、値は 0 以上 n 未満の頂点。
// push_or_decrease(v, key) は、v がすでにヒープにあれば鍵を下げて sift up し、無ければ積む。pop() は最小の (鍵, 頂点) を返す。
// pos_[v] がヒープの中の位置を持つので、同じ頂点は 1 つしか入らない (遅延削除をしない)。
// 口は std_pq.hpp、radix_heap.hpp、pairing_heap.hpp とそろえてある。名前と置き場所は仮で、NeoLibrary にはまだ置かない。
#include <utility>
#include <vector>
namespace heap {
template <int D> class DaryHeap {
 static_assert(D >= 2, "DaryHeap の D は 2 以上");
 public:
  // n は頂点の数。pos_ を n 個ぶん取る。
  explicit DaryHeap(int n): pos_(n, -1) {}
  bool empty() const { return size_ == 0; }
  [[gnu::always_inline]] void push_or_decrease(int v, unsigned long long key) {
    int i= pos_[v];
    if(i >= 0) {
      key_[i]= key;
    } else {
      i= size_++;
      if((int)key_.size() <= i) key_.push_back(key), val_.push_back(v);
      else key_[i]= key, val_[i]= v;
      pos_[v]= i;
    }
    sift_up(i);
  }
  std::pair<unsigned long long, int> pop() {
    const unsigned long long key= key_[0];
    const int v= val_[0];
    pos_[v]= -1;
    if(--size_ > 0) {
      const unsigned long long last_key= key_[size_];
      const int last_val= val_[size_];
      key_[0]= last_key, val_[0]= last_val;
      sift_down(0);
    }
    return {key, v};
  }
 private:
  static constexpr int parent_of(int i) { return (i - 1) / D; }
  // i の鍵を下げたとき、親と比べて上がっていく。
  void sift_up(int i) {
    const unsigned long long key= key_[i];
    const int v= val_[i];
    while(i > 0) {
      const int p= parent_of(i);
      if(key_[p] <= key) break;
      key_[i]= key_[p], val_[i]= val_[p], pos_[val_[i]]= i;
      i= p;
    }
    key_[i]= key, val_[i]= v, pos_[v]= i;
  }
  // 根を最後の要素で置き換えたとき、子のうち最小のものと比べて下がっていく。
  void sift_down(int i) {
    const unsigned long long key= key_[i];
    const int v= val_[i];
    for(;;) {
      const int first= D * i + 1;
      if(first >= size_) break;
      int best= first;
      const int end= first + D < size_ ? first + D : size_;
      for(int j= first + 1; j < end; ++j)
        if(key_[j] < key_[best]) best= j;
      if(key_[best] >= key) break;
      key_[i]= key_[best], val_[i]= val_[best], pos_[val_[i]]= i;
      i= best;
    }
    key_[i]= key, val_[i]= v, pos_[v]= i;
  }
  std::vector<unsigned long long> key_;
  std::vector<int> val_, pos_;
  int size_= 0;
};
}
