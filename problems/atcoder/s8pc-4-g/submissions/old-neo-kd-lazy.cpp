// 比べる相手。NeoLibrary の 2026-12-30 までの KdLazy (_shared/old-neo/KdLazy.hpp に写し) を使う。
// https://atcoder.jp/contests/s8pc-4/tasks/s8pc_4_g
// 部分木の範囲と深さの範囲への加算、その範囲の和、点の書き換えを KD 木 (遅延) で行う。
// 範囲は (オイラーツアーの行きがけ順, 根からの深さ) の直方体で、点の値は (和, 点の数) を持つ。
#include <array>
#include <cassert>
#include <sstream>
#include <string>
#include <vector>
#include "_shared/old-neo/KdLazy.hpp"
using namespace std;
bool test(int (*solve)(stringstream&, stringstream&), string in, string expected) {
 stringstream scin(in), scout;
 solve(scin, scout);
 return scout.str() == expected;
}
namespace TEST {
// 和と点の数。作用は加算で、点の数だけ足す。
struct ValSz {
 long long v;
 int sz;
};
struct Mon {
 using T= ValSz;
 static T ti() { return {0, 0}; }
 static T op(T a, T b) { return {a.v + b.v, a.sz + b.sz}; }
};
struct Add {
 using E= long long;
 static void mp(ValSz& v, E x) { v.v+= x * v.sz; }
 static void cp(E& pre, E suf) { pre+= suf; }
};
signed main(stringstream& scin, stringstream& scout) {
 int N, Q;
 scin >> N >> Q;
 int a[N];
 vector<vector<int>> adj(N);
 for(int i= 0; i < N; i++) {
  int p;
  scin >> p >> a[i];
  if(p != -1) adj[p].push_back(i);
 }
 vector<array<int, 4>> query(Q);
 int M= N;
 for(int i= 0; i < Q; i++) {
  int type;
  scin >> type;
  if(type == 1) {
   int v, d, x;
   scin >> v >> d >> x;
   query[i]= {type, v, d, x};
  } else if(type == 2) {
   int v, d;
   scin >> v >> d;
   query[i]= {type, v, d, -1};
  } else {
   int pr, ar;
   scin >> pr >> ar;
   adj[pr].push_back(M);
   query[i]= {type, M++, -1, ar};
   adj.resize(M);
  }
 }
 int in[M], out[M], dep[M];
 auto dfs= [&adj, &in, &out, &dep](auto self, int v, int d) -> void {
  static int t= 0;
  dep[v]= d, in[v]= t++;
  for(int u: adj[v]) self(self, u, d + 1);
  out[v]= t;
 };
 dfs(dfs, 0, 0);
 vector<array<int, 2>> pt(M);
 vector<ValSz> init(M);
 for(int i= 0; i < N; i++) pt[i]= {in[i], dep[i]}, init[i]= {a[i], 1};
 for(int i= N; i < M; i++) pt[i]= {in[i], dep[i]}, init[i]= {0, 0};
 old_neo::KdLazy<int, 2, Mon, Add> kdt(pt, init);
 for(auto [type, v, d, x]: query) {
  if(type == 1) kdt.apply({in[v], dep[v]}, {out[v], dep[v] + d + 1}, x);
  else if(type == 2) scout << kdt.prod({in[v], dep[v]}, {out[v], dep[v] + d + 1}).v << '\n';
  else kdt.set(v, {x, 1});
 }
 return 0;
}
}
signed main() {
 assert(test(TEST::main, "6 7\n-1 6\n0 5\n0 4\n2 3\n2 2\n1 1\n2 0 1\n1 0 2 1\n2 2 1\n3 3 3\n2 0 3\n3 3 4\n2 1 1\n", "15\n12\n30\n8\n"));
 assert(test(TEST::main, "7 9\n-1 1\n0 5\n0 7\n0 8\n1 3\n4 1\n5 1\n2 1 1\n2 1 2\n1 1 2 3\n1 4 1 1\n2 3 1\n2 0 2\n3 6 1\n3 7 11\n2 0 15\n", "8\n9\n8\n31\n49\n"));
 return 0;
}
