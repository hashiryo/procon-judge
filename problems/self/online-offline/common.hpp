#pragma once
// ライブラリを使う提出と参照実装が共有するもの。費用はどれも同じなので、ここに置いて解き方だけを変える。
#include "pj.hpp"

// 区間 [i, j) の費用。s は累積和で s[0] = 0。区間の和を目標の値に近づけたいので、差の 2 乗。
inline i64 seg_cost(const vector<i64> &s, int i, int j, i64 target) {
  const i64 d = s[j] - s[i] - target;
  return d * d;
}
