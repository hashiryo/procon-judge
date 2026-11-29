#pragma once
// 64 bit の鍵の radix heap。取り出す鍵が前より小さくならないこと (Dijkstra の距離) を使って、鍵を上位 bit の桶に分ける。
// 桶 k は、最後に取り出した鍵 last_ との排他的論理和の最上位の bit が k - 1 の鍵を持つ。last_ と同じ鍵は桶 0 に入り、次に取り出される。
// 押し直しで古い項目を消さない (遅延削除) ので、取り出し側が鍵を今の距離と比べて読み飛ばす。鍵は単調に増えること。
// 口は std_pq.hpp、dary_heap.hpp、pairing_heap.hpp とそろえてある。名前と置き場所は仮で、NeoLibrary にはまだ置かない。
#include <algorithm>
#include <utility>
#include <vector>
namespace heap {
class RadixHeap {
 public:
  // n は頂点の数。この実装では使わない (口をそろえるためだけに受ける)。
  explicit RadixHeap(int= 0) {}
  bool empty() const { return size_ == 0; }
  [[gnu::always_inline]] void push_or_decrease(int v, unsigned long long key) {
    bucket_[bucket_of(key ^ last_)].push_back({key, v}), ++size_;
  }
  std::pair<unsigned long long, int> pop() {
    if(bucket_[0].empty()) pull();
    --size_;
    const auto r= bucket_[0].back();
    bucket_[0].pop_back();
    return r;
  }
 private:
  // 0 なら 0、そうでなければ最上位の bit の位置 + 1 (1 以上 64 以下)。
  static int bucket_of(unsigned long long x) { return x ? 64 - __builtin_clzll(x) : 0; }
  // 桶 0 が空のとき、鍵のある一番下の桶 i を選び、その最小の鍵を last_ にして、桶 i の中身を配り直す。
  void pull() {
    int i= 1;
    while(bucket_[i].empty()) ++i;
    unsigned long long mn= bucket_[i][0].first;
    for(const auto& e: bucket_[i]) mn= std::min(mn, e.first);
    last_= mn;
    for(const auto& e: bucket_[i]) bucket_[bucket_of(e.first ^ last_)].push_back(e);
    bucket_[i].clear();
  }
  std::vector<std::pair<unsigned long long, int>> bucket_[65];
  unsigned long long last_= 0;
  int size_= 0;
};
}
