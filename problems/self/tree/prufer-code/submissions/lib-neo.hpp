#pragma once
// NeoLibrary の prufer_code / prufer_decode (neo/base/ds/tree/prufer_code.hpp) を呼ぶ提出。
// 次数と残った隣の xor を持ち、走査の添字と pending の葉で番号が最小の葉を辿る O(n)。
#include "neo/base/ds/tree/prufer_code.hpp"

struct Solver {
  vector<int> encode(int n, const vector<pair<int, int>> &edges) { return prufer_code(n, edges); }
  vector<pair<int, int>> decode(const vector<int> &code) { return prufer_decode(code); }
};
