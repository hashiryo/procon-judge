#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
#include "_shared/graph/graph.hpp"
// 強連結成分分解の隣接の引き方を比べるための試作。中身は NeoLibrary の strongly_connected_components と同じ (入次数 0 の
// 剥がしと path-based の反復の DFS) で、隣接だけを土台の CSR (graph.hpp の build_csr) に替える。CSR の dat の型と、
// 位置 k から行き先を読む dest をテンプレートで受け、頂点の CSR、辺の番号の CSR、 (行き先, 辺の番号) の CSR を同じ核で回す。
// 作業領域は NeoLibrary と同じく、2 MB 以上なら Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む。
namespace scc_csr_internal {
using u32= unsigned;
constexpr u32 NIL= ~u32(0);
// u32 の n 個分の作業領域。0 では埋めない。
class Buffer {
 static constexpr std::size_t H= std::size_t(1) << 21, P= 4096;
 u32* p= nullptr;
#ifdef __linux__
 std::size_t mapped= 0;  // mmap で取った大きさ
#endif
public:
 explicit Buffer(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(u32) >= H) {
   const std::size_t bytes= (n * sizeof(u32) + P - 1) & ~(P - 1);
   void* m= mmap(nullptr, bytes + H, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   if(m != MAP_FAILED) {
    char *q= static_cast<char*>(m), *a= reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(q) + H - 1) & ~(H - 1));
    if(a != q) munmap(q, a - q);
    munmap(a + bytes, q + H - a);
    madvise(a, bytes, MADV_HUGEPAGE);
    p= reinterpret_cast<u32*>(a), mapped= bytes;
    return;
   }
  }
#endif
  p= new u32[n];
 }
 ~Buffer() {
#ifdef __linux__
  if(mapped) {
   munmap(p, mapped);
   return;
  }
#endif
  delete[] p;
 }
 Buffer(const Buffer&)= delete;
 Buffer& operator=(const Buffer&)= delete;
 u32* get() const { return p; }
};
// start (n + 1 語) と dat (Dat の m 語) を 1 つの領域に取り、build に CSR を書かせてから path-based で分ける。
// dest(dat, k, v) は頂点 v の k 番目の隣接の行き先を返す。
template <class Dat, class Build, class Dest>
graph::SccResult decompose(const graph::Graph& g, Build build, Dest dest) {
 struct F {
  u32 v, i, e;  // 頂点と、隣接を読んでいる位置と、その終わり
 };
 const u32 N= g.n;
 const std::size_t m= g.es.size();
 auto W= [](std::size_t x) { return (x + 15) & ~std::size_t(15); };
 const std::size_t dw= (m * sizeof(Dat) + sizeof(u32) - 1) / sizeof(u32);
 Buffer buf(3 * W(N) + W(N + 1) + W(dw) + W(3 * std::size_t(N)) + W(N + 33) + W(N + 1));
 u32* cur= buf.get();
 auto take= [&](std::size_t x) {
  u32* r= cur;
  cur+= W(x);
  return r;
 };
 // ky: 鍵、start と dat: 隣接の CSR、st と bs: DFS のスタックと根の候補、fs: 呼び出しのフレーム、q と deg: 剥がしの待ち行列と入次数。
 int* start= reinterpret_cast<int*>(take(N + 1));
 Dat* dat= reinterpret_cast<Dat*>(take(dw));
 u32 *ky= take(N), *st= take(N), *bs= take(N);
 F* fs= reinterpret_cast<F*>(take(3 * std::size_t(N)));
 u32 *q= take(N + 33), *deg= take(N + 1);
 build(start, dat);
 std::memset(ky, 0, N * sizeof(u32)), std::memset(deg, 0, (N + 1) * sizeof(u32));
 for(auto& e: g.es) ++deg[e.v];
 // 入次数 0 の頂点を剥がす。剥がした頂点の鍵は NIL - (剥がした順)。積むかどうかは分岐にせず、毎回 q の末尾に書いて、
 // 入次数が 0 になったときだけ末尾を進める。16 個先の頂点の記録と、8 個先の頂点の隣接と入次数を先読みする。
 u32 qt= 0;
 for(u32 v= 0; v < N; ++v) q[qt]= v, qt+= deg[v] == 0;
 for(u32 qh= 0; qh < qt; ++qh) {
  const u32 a= q[std::min(qh + 16, qt - 1)];
  __builtin_prefetch(ky + a), __builtin_prefetch(start + a), __builtin_prefetch(dat + start[a]);
  const u32 b= q[std::min(qh + 8, qt - 1)];
  __builtin_prefetch(dat + start[b]), __builtin_prefetch(deg + std::min(u32(start[b + 1]), N));
  const u32 v= q[qh];
  ky[v]= NIL - qh;
  for(int k= start[v], e= start[v + 1]; k < e; ++k) {
   const u32 w= dest(dat, u32(k), v);
   q[qt]= w, qt+= --deg[w] == 0;
  }
 }
 const u32 P= qt;
 // path-based。鍵は st に載っている間はその位置 (1 から)、成分に入ったら成分の番号 (2N から下がる。どの位置より大きい)。
 u32 top= 0, bt= 0, cc= 2 * N;
 for(u32 r= 0; r < N; ++r) {
  if(ky[r]) continue;
  u32 v= r, i= u32(start[r]), e= u32(start[r + 1]);
  F* sp= fs;
  st[top++]= v, ky[v]= top, bs[bt++]= top;
  for(;;) {
   u32 w;
   if(i != e) w= dest(dat, i++, v);
   else {
    const u32 p= ky[v];
    if(p == bs[bt - 1]) {
     --bt;
     while(top >= p) ky[st[--top]]= cc;
     --cc;
    }
    if(sp == fs) break;
    --sp, v= sp->v, i= sp->i, e= sp->e;
    continue;
   }
   const u32 kw= ky[w];
   if(!kw) *sp++= {v, i, e}, v= w, i= u32(start[w]), e= u32(start[w + 1]), st[top++]= v, ky[v]= top, bs[bt++]= top;
   else
    while(kw < bs[bt - 1]) --bt;
  }
 }
 // 剥がした頂点は剥がした順、残りは剥がした数のあとに DFS で見つけた成分を並べる。
 graph::SccResult res{int(P + (2 * N - cc)), std::vector<int>(N)};
 const u32 base= cc + 1;
 for(u32 v= 0; v < N; ++v) {
  const u32 x= ky[v];
  res.comp[v]= int(x > 2 * N ? NIL - x : x - base + P);
 }
 return res;
}
}
