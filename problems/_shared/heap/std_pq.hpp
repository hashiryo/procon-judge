#pragma once
// std::priority_queue の薄い包み。ほかのヒープ (dary_heap、radix_heap、pairing_heap) と口をそろえるために置く。
// 押し直しで古い項目を消さない (遅延削除) ので、取り出し側が鍵を今の距離と比べて読み飛ばす。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
#include <functional>
#include <queue>
#include <utility>
#include <vector>
namespace heap {
class StdPq {
 public:
  // n は頂点の数。この実装では使わない (口をそろえるためだけに受ける)。
  explicit StdPq(int= 0) {}
  bool empty() const { return q_.empty(); }
  [[gnu::always_inline]] void push_or_decrease(int v, unsigned long long key) { q_.emplace(key, v); }
  std::pair<unsigned long long, int> pop() {
    const auto r= q_.top();
    q_.pop();
    return r;
  }
 private:
  std::priority_queue<std::pair<unsigned long long, int>, std::vector<std::pair<unsigned long long, int>>,
                      std::greater<std::pair<unsigned long long, int>>>
      q_;
};
}
