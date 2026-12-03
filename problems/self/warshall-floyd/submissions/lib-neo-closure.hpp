#pragma once
#include "../common.hpp"
#include "neo/base/core/linalg/closure.hpp"
// NeoLibrary の MinPlus を半環にして、閉包 (neo/base/core/linalg/closure.hpp の closure) に距離行列を渡す。
// 入力の重みは 1 以上で負の閉路は無いので、条件 2 (どの閉路でも 1 ⊕ c = 1) の道だけを使う。
// ハーネスの「辺が無い」は WF_INF = 10^9 で、MinPlus の zero() = INF = 2^30 - 1 とは違うが、closure は zero() を
// 使わず、和 10^9 + 10^9 が int に収まるので、そのまま動く。
struct WF {
 int V, Vp;
 i32* d;
 WF(int v, int vp, i32* dist): V(v), Vp(vp), d(dist) {}
 void run() { closure<MinPlus<i32>>(V, d, Vp); }
};
