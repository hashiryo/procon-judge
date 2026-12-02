#pragma once
#include "../common.hpp"
#include "_shared/closure/closure.hpp"
// lib-neo-closure.hpp と同じ閉包を、2 行ずつ進める道 (inplace_pairs) で求める。a[k][*] の読みを 2 行で
// 分け合うので、1 要素あたりの読みが 2 回から 1.5 回になる。
struct WF {
 int V, Vp;
 i32* d;
 WF(int v, int vp, i32* dist): V(v), Vp(vp), d(dist) {}
 void run() { closure::inplace_pairs<MinPlus<i32>>(V, d, Vp); }
};
