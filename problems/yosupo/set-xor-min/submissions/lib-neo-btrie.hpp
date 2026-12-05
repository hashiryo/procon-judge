#pragma once
#include "pj.hpp"
#include "neo/base/ds/set/BinaryTrie.hpp"

// NeoLibrary の BinaryTrie (30 bit の非負整数の多重集合、二分トライ) で、集合の要素 y について min(y xor x) を引く。
// 節は 2^18 個ずつのブロックに分けて置き、必要になったら足す。除いて空になった節は回収して使い回す。
// この問題の集合は、既にある値を入れても何もせず、無い値を除いても何もしないので、count で確かめてから入れる。
struct Solver {
  BinaryTrie<30> t;

  void insert(int x) {
    if(!t.count(u32(x))) t.insert(u32(x));
  }

  // 入れるのが同じ値でも 1 個までなので、erase は無い値を渡しても何もしない (戻り値を見なくてよい)。
  void erase(int x) { t.erase(u32(x)); }

  // xor_min は要素 y を返すので、x を掛けて min(y xor x) にする。
  int xor_min(int x) { return int(t.xor_min(u32(x)) ^ u32(x)); }
};
