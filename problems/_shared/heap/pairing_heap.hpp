#pragma once
// Dijkstra 用の pairing heap (decrease-key あり)。鍵は 64 bit の符号なし整数、値は 0 以上 n 未満の頂点。
// 根が最小で、子は兄弟の連結リストに持つ。push_or_decrease は、頂点が根でなければ親から切り離して根と meld する。
// pop は子を 2 つずつ meld してから右から順に畳む (two-pass)。
// 口は std_pq.hpp、dary_heap.hpp、radix_heap.hpp とそろえてある。名前と置き場所は仮で、NeoLibrary にはまだ置かない。
#include <cstddef>
#include <utility>
#include <vector>
namespace heap {
class PairingHeap {
 public:
  // n は頂点の数。pos_ を n 個ぶん取る。
  explicit PairingHeap(int n): pos_(n, -1) {}
  bool empty() const { return root_ < 0; }
  [[gnu::always_inline]] void push_or_decrease(int v, unsigned long long key) {
    const int i= pos_[v];
    if(i < 0) {
      pos_[v]= make_node(key, v);
      root_= meld(root_, pos_[v]);
    } else {
      node_[i].key= key;
      if(node_[i].par >= 0) cut(i), root_= meld(root_, i);
    }
  }
  std::pair<unsigned long long, int> pop() {
    const Node r= node_[root_];
    pos_[r.val]= -1;
    root_= merge_children(r.child);
    return {r.key, r.val};
  }
 private:
  // par は親 (根なら -1)、sib は次の兄弟 (無ければ -1)、prv は前の兄弟 (最初の子なら -1)。
  struct Node {
    unsigned long long key;
    int val, child, sib, prv, par;
  };
  int make_node(unsigned long long key, int v) {
    node_.push_back({key, v, -1, -1, -1, -1});
    return (int)node_.size() - 1;
  }
  // 2 つの根 (par が -1) のうち鍵の小さいほうを根にして、もう一方を最初の子にする。
  int meld(int a, int b) {
    if(a < 0) return b;
    if(b < 0) return a;
    if(node_[a].key > node_[b].key) {
      const int t= a;
      a= b, b= t;
    }
    node_[b].par= a, node_[b].prv= -1, node_[b].sib= node_[a].child;
    if(node_[a].child >= 0) node_[node_[a].child].prv= b;
    node_[a].child= b;
    return a;
  }
  // 親から切り離す。兄弟の連結リストから外す。
  void cut(int x) {
    const int p= node_[x].par, prv= node_[x].prv, sib= node_[x].sib;
    if(prv >= 0) node_[prv].sib= sib;
    else node_[p].child= sib;
    if(sib >= 0) node_[sib].prv= prv;
    node_[x].par= node_[x].sib= node_[x].prv= -1;
  }
  // 子の連結リストを 2 つずつ meld し、その結果を右から順に畳んで 1 つの木にする。
  int merge_children(int c) {
    if(c < 0) return -1;
    tmp1_.clear();
    for(int x= c; x >= 0;) {
      const int sib= node_[x].sib;
      node_[x].sib= node_[x].prv= node_[x].par= -1;
      tmp1_.push_back(x);
      x= sib;
    }
    tmp2_.clear();
    for(std::size_t i= 0; i + 1 < tmp1_.size(); i+= 2) tmp2_.push_back(meld(tmp1_[i], tmp1_[i + 1]));
    if(tmp1_.size() & 1) tmp2_.push_back(tmp1_.back());
    int r= -1;
    for(std::size_t i= tmp2_.size(); i--;) r= meld(tmp2_[i], r);
    return r;
  }
  std::vector<Node> node_;
  std::vector<int> pos_, tmp1_, tmp2_;
  int root_= -1;
};
}
