#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/euler_transform.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
// 袋の中身は「金塊と空でない袋」の多重集合で、重さ k の品物が a_k 種類あるときの母関数は ∏_k (1 - x^k)^(-a_k)。
// a_k = (重さ k の金塊の数) + (重さ k の袋の数) で、重さ k の袋の数は重さ k - 1 の中身の数に等しい。
// よって ans = x * (MSET(g + ans) - 1) の不動点。MSET の係数 i は入力の i 次までで決まるので、
// f_i = g_i + ans_i を 1 つずつ渡しながら、MSET の係数 m_i を 1 つずつ受け取れば解ける。
signed main() {
 using Z= ZMod<998244353>;
 int W, K;
 in >> W >> K;
 vector<Z> g(W + 1, Z());
 for (int i= 0; i < K; ++i) {
  int w;
  in >> w;
  g[w]+= Z(1);
 }
 relaxed::RelaxedEulerTransform<Z> et;
 vector<Z> m(W);
 for (int i= 0; i < W; ++i) {
  // f_0 = 0、f_1 = g_1 (空の袋は数えない)、f_i = g_i + ans_i = g_i + m_{i-1} (i >= 2)。
  const Z f_i= g[i] + (i >= 2 ? m[i - 1] : Z());
  m[i]= et.next(f_i);
 }
 for (int i= 2; i <= W; ++i) out << m[i - 1].val() << '\n';
 return 0;
}
