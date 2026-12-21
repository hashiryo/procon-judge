#pragma once
#include <cstdint>
#include <vector>
#include "neo/algo/optimize/sequence/dynamic_interval_scheduling.hpp"

// NeoLibrary の DynamicIntervalScheduling で、各操作のあとの互いに重ならない区間の最大個数を返す。
// 削除の操作は区間 [l, r) で来るので、(l, r) ごとに取っ手の列を持ち、同じ区間が複数あれば最後に入れた取っ手から取り出して消す。
// 操作の列を先に読み、(l, r) を 64 bit の鍵にして開番地の表で区間ごとの番号を振る。
// 同じ区間の取っ手の列は、挿入のたびに作った番号の連結リストのスタックで持ち、表と別に配列を確保しない。
inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  const int q = (int)ops.size();
  std::vector<int> res;
  res.reserve(q);
  if (q == 0) return res;
  int cap = 4;
  while (cap < 2 * q) cap <<= 1;
  const unsigned mask = (unsigned)cap - 1;
  const int shift = 64 - __builtin_ctz((unsigned)cap);
  std::vector<unsigned long long> keys(cap, 0);
  std::vector<int> ids(cap);
  std::vector<int> top(q);
  std::vector<int> prev(q), hval(q);
  int nid = 0, ni = 0;
  DynamicIntervalScheduling ds(n);
  for (const auto& op : ops) {
    const unsigned long long key = (unsigned long long)(unsigned)op.l << 32 | (unsigned)op.r;
    unsigned pos = (unsigned)((key * 11400714819323198485ull) >> shift);
    while (keys[pos] != 0 && keys[pos] != key) pos = (pos + 1) & mask;
    int id;
    if (keys[pos] == 0) {
      keys[pos] = key;
      id = nid++;
      ids[pos] = id;
      top[id] = -1;
    } else {
      id = ids[pos];
    }
    if (op.type == 1) {
      const int h = ds.insert(op.l, op.r);
      prev[ni] = top[id];
      hval[ni] = h;
      top[id] = ni++;
    } else {
      const int k = top[id];
      top[id] = prev[k];
      ds.erase(hval[k]);
    }
    res.push_back(ds.answer());
  }
  return res;
}
