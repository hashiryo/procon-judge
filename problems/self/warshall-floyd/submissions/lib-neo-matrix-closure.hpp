#pragma once
#include "../common.hpp"
#include "neo/base/core/linalg/matrix_closure.hpp"
// Matrix を受ける閉包の包み (neo/base/core/linalg/matrix_closure.hpp の closure) の確かめ。行列に写してから閉じ、書き戻す。
// 値の約束は lib-neo-closure.hpp と同じ。
struct WF {
 int V, Vp;
 i32* d;
 WF(int v, int vp, i32* dist): V(v), Vp(vp), d(dist) {}
 void run() {
  Matrix<MinPlus<i32>> a(V, V);
  for(int i= 0; i < V; ++i)
   for(int j= 0; j < V; ++j) a[i][j]= d[size_t(i) * Vp + j];
  const Matrix<MinPlus<i32>> c= closure(a);
  for(int i= 0; i < V; ++i)
   for(int j= 0; j < V; ++j) d[size_t(i) * Vp + j]= c[i][j];
 }
};
