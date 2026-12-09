#pragma once
// yosupo-scc の提出。NeoLibrary の neo/base/core/graph/adjacency.hpp を、using namespace std のある提出の形で
// 組めることと、答えが合うことを見るためのもの。速さは比べない。
// 核は 1 回目の試作 (scc_csr_vertex.hpp) と同じで、入次数 0 の剥がしと path-based の DFS、成分の番号の付け方も
// 同じ。隣接の組み立てだけを adjacency_vertex (頂点の CSR) に替える。作業領域は vector で取り、huge page は頼まない。
#include "pj.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"

namespace scc_adjacency_internal {
using u32= unsigned;
constexpr u32 NIL= ~u32(0);
// DFS のフレーム。頂点と、隣接 (adj[v]) を読んでいる位置と、その終わり。
struct Frame {
 u32 v, i, e;
};
}
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 int cnt= 0;
 vector<int> comp_;
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() {
  using namespace scc_adjacency_internal;
  const u32 N= u32(n);
  const CSR<int> adj= adjacency_vertex(n, es, Dir::forward);
  // ky: 鍵、deg: 入次数、q: 剥がしの待ち行列。
  vector<u32> ky(N), deg(N + 1, 0), q(N + 33);
  for(size_t i= 0; i < es.size(); ++i) {
   const auto& [u, v]= es[i];
   ++deg[v];
  }
  // 入次数 0 の頂点を剥がす。剥がした頂点の鍵は NIL - (剥がした順)。
  u32 qt= 0;
  for(u32 v= 0; v < N; ++v) q[qt]= v, qt+= deg[v] == 0;
  for(u32 qh= 0; qh < qt; ++qh) {
   const u32 v= q[qh];
   ky[v]= NIL - qh;
   for(int w: adj[v]) q[qt]= u32(w), qt+= --deg[w] == 0;
  }
  const u32 P= qt;
  // path-based。鍵はスタックに載っている間はその位置 (1 から)、成分に入ったら成分の番号 (2N から下がる。
  // どの位置より大きい)。
  vector<u32> st(N), bs(N);
  vector<Frame> fs(N);
  Frame* const fb= fs.data();
  u32 top= 0, bt= 0, cc= 2 * N;
  for(u32 r= 0; r < N; ++r) {
   if(ky[r]) continue;
   u32 v= r, i= 0, e= u32(adj[r].size());
   Frame* sp= fb;
   st[top++]= v, ky[v]= top, bs[bt++]= top;
   for(;;) {
    u32 w;
    if(i != e) w= u32(adj[v][i++]);
    else {
     const u32 p= ky[v];
     if(p == bs[bt - 1]) {
      --bt;
      while(top >= p) ky[st[--top]]= cc;
      --cc;
     }
     if(sp == fb) break;
     --sp, v= sp->v, i= sp->i, e= sp->e;
     continue;
    }
    const u32 kw= ky[w];
    if(!kw) *sp++= {v, i, e}, v= w, i= 0, e= u32(adj[w].size()), st[top++]= v, ky[v]= top, bs[bt++]= top;
    else
     while(kw < bs[bt - 1]) --bt;
   }
  }
  // 剥がした頂点は剥がした順、残りは剥がした数のあとに DFS で見つけた成分を並べる。
  cnt= int(P + (2 * N - cc));
  comp_.assign(n, 0);
  const u32 base= cc + 1;
  for(u32 v= 0; v < N; ++v) {
   const u32 x= ky[v];
   comp_[v]= int(x > 2 * N ? NIL - x : x - base + P);
  }
 }
 int count() const { return cnt; }
 int comp(int v) const { return comp_[v]; }
};
