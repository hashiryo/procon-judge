// NeoLibrary の畳み込み (2 つの NTT 素数) と Garner の復元で、木の距離の頻度表を出す。
// 今の Library の lib.cpp (mylib/fft/Polynomial.hpp の Polynomial<long long> で重心分解) と
// 同じ算法。係数は N^2/2 まで大きくなり ZMod の法 (2^30 未満) に収まらないので、
// 998244353 と 897581057 の 2 つの法で同じ計算をして、最後に復元する
// (2 つの積は 8.9e17 で、N <= 2e5 の答え 2e10 より大きい)。
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;

namespace freq_table {
template <class Mint> vector<Mint> distance_counts(int N, const vector<vector<int>>& tree) {
 vector<char> used(N, 0);
 vector<int> sz(N), par(N), order, sv, pv, dv;
 vector<Mint> num, cnt, ans(N + 1);
 const auto collect= [&](int rt) {
  order.clear(), order.push_back(rt), par[rt]= -1;
  for(size_t i= 0; i < order.size(); ++i) {
   const int v= order[i];
   for(int u: tree[v])
    if(u != par[v] && !used[u]) par[u]= v, order.push_back(u);
  }
  for(int i= int(order.size()) - 1; i >= 0; --i) {
   const int v= order[i];
   sz[v]= 1;
   for(int u: tree[v])
    if(!used[u] && par[u] == v) sz[v]+= sz[u];
  }
 };
 const auto decompose= [&](auto&& self, int rt) -> void {
  collect(rt);
  const int total= int(order.size());
  int c= rt;
  for(int nxt;; c= nxt) {
   nxt= -1;
   for(int u: tree[c])
    if(!used[u] && u != par[c] && sz[u] > total / 2) {
     nxt= u;
     break;
    }
   if(nxt < 0) break;
  }
  used[c]= 1;
  // 重心を除いた各部分木の深さごとの個数を足し、その 2 乗を引く。
  cnt.assign(1, Mint(1));
  for(int ch: tree[c]) {
   if(used[ch]) continue;
   num.clear(), sv.assign(1, ch), pv.assign(1, c), dv.assign(1, 1);
   for(size_t i= 0; i < sv.size(); ++i) {
    const int v= sv[i], p= pv[i], d= dv[i];
    if(int(num.size()) <= d) num.resize(d + 1, Mint());
    num[d]+= 1;
    for(int u: tree[v])
     if(u != p && !used[u]) sv.push_back(u), pv.push_back(v), dv.push_back(d + 1);
   }
   if(cnt.size() < num.size()) cnt.resize(num.size(), Mint());
   for(size_t i= 0; i < num.size(); ++i) cnt[i]+= num[i];
   const auto sq= convolve(num, num);
   if(ans.size() < sq.size()) ans.resize(sq.size(), Mint());
   for(size_t i= 0; i < sq.size(); ++i) ans[i]-= sq[i];
  }
  const auto sq= convolve(cnt, cnt);
  if(ans.size() < sq.size()) ans.resize(sq.size(), Mint());
  for(size_t i= 0; i < sq.size(); ++i) ans[i]+= sq[i];
  for(int next: tree[c])
   if(!used[next]) self(self, next);
 };
 decompose(decompose, 0);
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
 vector<vector<int>> tree(N);
 vector<pair<int, int>> es(N - 1);
 in >> es;
 for(auto [u, v]: es) tree[u].push_back(v), tree[v].push_back(u);
 constexpr unsigned P1= 998244353, P2= 897581057;
 const auto a1= freq_table::distance_counts<ZMod<P1>>(N, tree);
 const auto a2= freq_table::distance_counts<ZMod<P2>>(N, tree);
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
