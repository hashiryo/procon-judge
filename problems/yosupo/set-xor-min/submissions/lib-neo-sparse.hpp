#pragma once
#include "pj.hpp"
#include "neo/base/ds/set/SparseFastSet.hpp"

// NeoLibrary の SparseFastSet (値が 2 個以上ある塊だけを作る 64 分木) で、xor_min で x と xor して最小になる要素を引く。
struct Solver {
  SparseFastSet s;
  Solver() : s(1 << 30) {}
  void insert(int x) { s.insert(x); }
  void erase(int x) { s.erase(x); }
  int xor_min(int x) { return s.xor_min(x) ^ x; }
};
