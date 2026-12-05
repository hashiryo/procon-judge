#pragma once
// NeoLibrary の SubsequenceAutomaton<26> (neo/base/ds/string/SubsequenceAutomaton.hpp) を呼ぶ提出。
// 文字の種類の数は型で受け、行 i は行 i + 1 を写して文字の欄だけ i にする。
#include "neo/base/ds/string/SubsequenceAutomaton.hpp"

struct Solver {
  SubsequenceAutomaton<26> a;
  explicit Solver(const string &s) : a(s, [](char c) { return (int)(c - 'a'); }) {}
  int next(int i, int c) const { return a.next(i, c); }
};
