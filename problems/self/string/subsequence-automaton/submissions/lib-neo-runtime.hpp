#pragma once
// NeoLibrary の RuntimeSubsequenceAutomaton (neo/base/ds/string/SubsequenceAutomaton.hpp) を呼ぶ提出。
// 文字の種類の数は実行時に受け、文字列に出る最大の文字から決める。列の文字が 2 種類なら表は 8 MB で済む。
#include "neo/base/ds/string/SubsequenceAutomaton.hpp"

struct Solver {
  RuntimeSubsequenceAutomaton a;
  explicit Solver(const string &s) : a(s, [](char c) { return (int)(c - 'a'); }) {}
  int next(int i, int c) const { return a.next(i, c); }
};
