// NeoLibrary の半オンラインの畳み込み (neo/base/core/poly/relaxed.hpp) で
// d_v = [v = 0] + x Σ_(v に接する道 i) p_i d_(もう一方の端) の係数を次数の順に解く。
// 今の Library の lib.cpp (mylib/fft/FormalPowerSeries.hpp の遅延評価) と同じ算法で、
// 道ごとに半オンラインの畳み込み 2 本 (両端から) を持ち、d[s][k] を k の小さい順に決める。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/relaxed.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N, M, T;
 in >> N >> M >> T;
 vector<int> a(M), b(M);
 vector<vector<Mint>> p(M, vector<Mint>(T));
 for(int i= 0; i < M; i++) {
  in >> a[i] >> b[i], a[i]--, b[i]--;
  for(int j= 0; j < T; j++) in >> p[i][j];
 }
 // 道 i = (a, b) ごとに、a の側と b の側の半オンラインの畳み込みを持つ。
 vector<relaxed::SemiRelaxedConvolution<Mint>> from_a, from_b;
 from_a.reserve(M), from_b.reserve(M);
 for(int i= 0; i < M; i++) from_a.emplace_back(p[i]), from_b.emplace_back(p[i]);
 // 畳み込みの番号。2 i は d[a] を受け取って d[b] に足す側、2 i + 1 は d[b] を受け取って d[a] に足す側。
 // feed[s] は d[s] を渡す畳み込み、read[s] は返り値を d[s] に足す畳み込み。
 vector<vector<int>> feed(N), read(N);
 for(int i= 0; i < M; i++) {
  feed[a[i]].push_back(2 * i), read[b[i]].push_back(2 * i);
  feed[b[i]].push_back(2 * i + 1), read[a[i]].push_back(2 * i + 1);
 }
 vector<vector<Mint>> d(N, vector<Mint>(T + 1));
 vector<Mint> last(2 * M);  // 各畳み込みが返した最新の係数 (次の次数に足す分)
 // k 次の係数は k - 1 次までの返り値だけから決まるので、全頂点の k 次を先に決めてから、
 // その係数を各畳み込みに渡す (渡すと返り値が k 次のものに入れ替わるため)。
 for(int k= 0; k <= T; k++) {
  for(int s= 0; s < N; s++) {
   Mint v= (k == 0 && s == 0) ? Mint(1) : Mint();
   if(k)
    for(int e: read[s]) v+= last[e];
   d[s][k]= v;
  }
  for(int s= 0; s < N; s++)
   for(int e: feed[s]) {
    const int i= e >> 1;
    last[e]= (e & 1) ? from_b[i].next(d[s][k]) : from_a[i].next(d[s][k]);
   }
 }
 out << d[0][T] << '\n';
 return 0;
}
