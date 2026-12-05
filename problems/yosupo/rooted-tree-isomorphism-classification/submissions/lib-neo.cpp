// https://judge.yosupo.jp/problem/rooted_tree_isomorphism_classification
// 根付き木のハッシュ: 頂点 v の部分木の高さ dep[v] と、部分木のハッシュ dp[v] = Π (dp[u] + hash[dep[u]]) を
// 下から計算し (hash[d] は深さごとの乱数の 2 つ組)、同じハッシュの頂点を同じ類にする (今の Library の lib.cpp と同じ算法)。
// 法が 2^61 - 1 の GF2p61m1 は 2^61 の法のハッシュ用の型で、掛け算は 128 bit の積を 61 bit で折る。
// p_i < i なので、i を N - 1 から 0 へ下ろすだけで子が先に決まる。
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/GF2p61m1.hpp"
#include "neo/base/core/algebra/Pointwise.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/util/rng.hpp"
using namespace std;
signed main() {
 Scanner in;
 Printer out;
 const int N= in.read();
 vector<int> par(N);
 for(int i= 1; i < N; ++i) par[i]= in.read();
 using Mint= GF2p61m1;
 using K= Pointwise<Mint, Mint>;
 vector<int> dep(N, 0);
 vector<K> dp(N, K(1)), hash(N);
 for(auto& x: hash) x= K{Mint(rng(2, Mint::mod() - 1)), Mint(rng(2, Mint::mod() - 1))};
 for(int v= N; v--;) {
  if(!v) continue;
  const int p= par[v];
  dp[p]*= dp[v] + hash[dep[v]];
  dep[p]= max(dep[p], dep[v] + 1);
 }
 // compress の代わりに、値の 2 つ組を並べて順位を振る (NeoLibrary の compress は整数の列だけを受ける)。
 vector<pair<unsigned long long, unsigned long long>> key(N);
 for(int i= 0; i < N; ++i) key[i]= {get<0>(dp[i]).val(), get<1>(dp[i]).val()};
 vector<pair<unsigned long long, unsigned long long>> xs= key;
 sort(xs.begin(), xs.end()), xs.erase(unique(xs.begin(), xs.end()), xs.end());
 out << xs.size() << '\n';
 for(int i= 0; i < N; ++i) out << int(lower_bound(xs.begin(), xs.end(), key[i]) - xs.begin()) << " \n"[i == N - 1];
 return 0;
}
