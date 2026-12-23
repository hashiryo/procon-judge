// https://judge.yosupo.jp/problem/rooted_tree_isomorphism_classification
// 根付き木のハッシュ: 頂点 v の部分木の高さ dep[v] と、部分木のハッシュ dp[v] = Π (dp[u] + hash[dep[u]]) を
// 下から計算し (hash[d] は深さごとの乱数の 2 つ組)、同じハッシュの頂点を同じ類にする (今の Library の lib.cpp と同じ算法)。
// 法が 2^61 - 1 の GF2p61m1 は 2^61 の法のハッシュ用の型で、掛け算は 128 bit の積を 61 bit で折る。
// p_i < i なので、i を N - 1 から 0 へ下ろすだけで子が先に決まる。同じ値の 2 つ組は HashMap で同じ番号にする。
#include <algorithm>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/GF2p61m1.hpp"
#include "neo/base/core/algebra/Pointwise.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/core/util/rng.hpp"
#include "neo/base/ds/hash/HashMap.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<int> par(N - 1);
 in >> par;
 using Mint= GF2p61m1;
 using K= Pointwise<Mint, Mint>;
 vector<int> dep(N, 0);
 vector<K> dp(N, K(1)), hash(N);
 for(auto& x: hash) x= K{Mint(rng(2, Mint::mod() - 1)), Mint(rng(2, Mint::mod() - 1))};
 for(int v= N; --v;) {
  const int p= par[v - 1];
  dp[p]*= dp[v] + hash[dep[v]];
  dep[p]= max(dep[p], dep[v] + 1);
 }
 // 2 つ組を乱数の奇数で 1 語に混ぜ、HashMap で出てきた順に番号を振る。
 const unsigned long long mul= rng(1ull << 62) * 2 + 1;
 HashMap<int> id;
 vector<int> cls(N);
 int k= 0;
 for(int i= 0; i < N; ++i) {
  int& x= id[get<0>(dp[i]).val() + get<1>(dp[i]).val() * mul];
  if(!x) x= ++k;
  cls[i]= x - 1;
 }
 out.print(k);
 out.print(cls);
 out.flush();
}
