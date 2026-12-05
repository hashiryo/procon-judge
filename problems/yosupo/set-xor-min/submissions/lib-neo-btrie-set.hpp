#pragma once
#include "pj.hpp"
#include "neo/base/ds/set/BinaryTrie.hpp"

// NeoLibrary の BinaryTrie (30 bit の非負整数の多重集合、二分トライ) を、集合として使う提出。
// この問題の集合は、既にある値を入れても何もせず、無い値を除いても何もしない。挿入は
// insert_if_absent で無いときだけ入れ、count で確かめてから insert する 2 回の下りを 1 回にする。
struct Solver {
  BinaryTrie<30> t;

  void insert(int x) { t.insert_if_absent(u32(x)); }

  // 入れるのが同じ値でも 1 個までなので、erase は無い値を渡しても何もしない (戻り値を見なくてよい)。
  void erase(int x) { t.erase(u32(x)); }

  // xor_min は要素 y を返すので、x を掛けて min(y xor x) にする。
  int xor_min(int x) { return int(t.xor_min(u32(x)) ^ u32(x)); }
};
