// NeoLibrary の重心分解 (CentroidDecomposition) と畳み込み (2 つの NTT 素数) と Garner の復元で、木の距離の頻度表を出す。
// 算法は今の lib-neo.cpp と同じ。重心を除いた部分木ごとの深さの個数の 2 乗を引いて、全体の 2 乗を足す。
// 係数は N^2/2 まで大きくなり ZMod の法 (2^30 未満) に収まらないので、998244353 と 897581057 の
// 2 つの法で同じ計算をして、最後に復元する (2 つの積は 8.9e17 で、N <= 2e5 の答え 2e10 より大きい)。
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/ds/tree/CentroidDecomposition.hpp"
using namespace std;

namespace freq_table {
template <class Mint> vector<Mint> distance_counts(int N, const vector<pair<int, int>>& es) {
 CentroidDecomposition cd(N, es);
 vector<Mint> ans(N + 1), cnt, child_num;
 vector<int> child_of(N, -1), len, off, num;
 cd.run([&](int, int) {
  const vector<int>& comp2= cd.comp2;
  const int* distc= cd.distc.data();
  const int* first= cd.first.data();
  const int total= (int)comp2.size();
  // comp2 は c から近い順なので、先頭の次から並ぶ距離 1 の頂点が子成分の根で、その並びが子成分の番号の並びになる。
  int nc= 0;
  for(int i= 1; i < total && distc[comp2[i]] == 1; ++i) child_of[comp2[i]]= nc++;
  // 子成分ごとの列の長さ (最大距離 + 1)。
  len.assign(nc, 1);
  for(int i= 1; i < total; ++i) {
   const int u= comp2[i], j= child_of[first[u]];
   if(distc[u] + 1 > len[j]) len[j]= distc[u] + 1;
  }
  // 全体の列。c 自身が距離 0 に入る。
  cnt.assign(cd.maxdc + 1, Mint());
  cnt[0]= Mint(1);
  for(int i= 1; i < total; ++i) cnt[distc[comp2[i]]]+= Mint(1);
  // 子成分の列を 1 本の配列に詰める。子成分の番号は先頭から順に振るので、off から詰められる。
  off.resize(nc);
  int m= 0;
  for(int j= 0; j < nc; ++j) off[j]= m, m+= len[j];
  num.assign(m, 0);
  for(int i= 1; i < total; ++i) {
   const int u= comp2[i], j= child_of[first[u]];
   ++num[off[j] + distc[u]];
  }
  for(int j= 0; j < nc; ++j) {
   child_num.assign(num.begin() + off[j], num.begin() + off[j] + len[j]);
   const auto sq= convolve(child_num, child_num);
   if(ans.size() < sq.size()) ans.resize(sq.size(), Mint());
   for(size_t i= 0; i < sq.size(); ++i) ans[i]-= sq[i];
  }
  const auto sq= convolve(cnt, cnt);
  if(ans.size() < sq.size()) ans.resize(sq.size(), Mint());
  for(size_t i= 0; i < sq.size(); ++i) ans[i]+= sq[i];
 });
 const Mint half= Mint(2).inv();
 for(auto& x: ans) x*= half;
 return ans;
}
}  // namespace freq_table

signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<pair<int, int>> es(N > 1 ? N - 1 : 0);
 in >> es;
 constexpr unsigned P1= 998244353, P2= 897581057;
 const auto a1= freq_table::distance_counts<ZMod<P1>>(N, es);
 const auto a2= freq_table::distance_counts<ZMod<P2>>(N, es);
 // x = r1 mod P1、x = r2 mod P2 から 0 <= x < P1 P2 を戻す。
 unsigned long long t2= 1, b= P1 % P2, e= P2 - 2;
 while(e) {
  if(e & 1) t2= t2 * b % P2;
  b= b * b % P2, e>>= 1;
 }
 vector<unsigned long long> freq(N - 1);
 for(int i= 1; i < N; i++) {
  const unsigned long long r1= a1[i].val(), r2= a2[i].val();
  freq[i - 1]= r1 + (unsigned long long)P1 * ((r2 + P2 - r1 % P2) % P2 * t2 % P2);
 }
 out.print(freq);
 return 0;
}
