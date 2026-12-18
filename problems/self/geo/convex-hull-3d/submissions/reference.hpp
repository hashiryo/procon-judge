#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>
// 参照実装。素直な逐次添加で、点を足すたびに生きている面を全部見て可視の面を探す O(N * 面の数)。
// 同じ点は 1 つにまとめ、全部の点が同一平面か同一直線か、異なる点が 3 個以下なら空を返す。
// さいごに共平面の面をまとめて、共平面の点の 2 次元凸包で三角形に分け直し、面の中や辺の上の点を
// 頂点から外す。返す面は入力の添字で、外向き。
namespace convex_hull_3d_reference_internal {
using i64= long long;
using i128= __int128;
using P= std::array<i64, 3>;
inline i128 orient(const P& a, const P& b, const P& c, const P& d) {
 const i128 abx= (i128)b[0] - a[0], aby= (i128)b[1] - a[1], abz= (i128)b[2] - a[2];
 const i128 acx= (i128)c[0] - a[0], acy= (i128)c[1] - a[1], acz= (i128)c[2] - a[2];
 const i128 adx= (i128)d[0] - a[0], ady= (i128)d[1] - a[1], adz= (i128)d[2] - a[2];
 return abx * (acy * adz - acz * ady) - aby * (acx * adz - acz * adx) + abz * (acx * ady - acy * adx);
}
inline bool non_collinear(const P& a, const P& b, const P& c) {
 const i128 ux= (i128)b[0] - a[0], uy= (i128)b[1] - a[1], uz= (i128)b[2] - a[2];
 const i128 vx= (i128)c[0] - a[0], vy= (i128)c[1] - a[1], vz= (i128)c[2] - a[2];
 return uy * vz - uz * vy != 0 || uz * vx - ux * vz != 0 || ux * vy - uy * vx != 0;
}
inline i128 abs128(i128 x) { return x < 0 ? -x : x; }
struct Face {
 int v[3];
 int nb[3];
 i128 nx, ny, nz;
 bool alive;
 int pos;
};
struct Hor {
 int u, v, g;
};
}  // namespace convex_hull_3d_reference_internal
inline std::vector<std::array<int, 3>> run(const std::vector<std::array<long long, 3>>& src) {
 using namespace convex_hull_3d_reference_internal;
 const int src_n= (int)src.size();
 std::vector<int> idx(src_n);
 for(int i= 0; i < src_n; ++i) idx[i]= i;
 std::sort(idx.begin(), idx.end(), [&](int i, int j) {
  if(src[i] < src[j]) return true;
  if(src[j] < src[i]) return false;
  return i < j;
 });
 std::vector<P> ps;
 std::vector<int> orig;
 for(int i : idx) {
  if(ps.empty() || ps.back() != src[i]) ps.push_back(src[i]), orig.push_back(i);
 }
 const int m= (int)ps.size();
 if(m < 4) return {};
 int ia= 0, ib= 1, ic= -1;
 for(int i= 2; i < m; ++i) {
  if(non_collinear(ps[ia], ps[ib], ps[i])) {
   ic= i;
   break;
  }
 }
 if(ic < 0) return {};
 int idd= -1;
 for(int i= ic + 1; i < m; ++i) {
  if(orient(ps[ia], ps[ib], ps[ic], ps[i]) != 0) {
   idd= i;
   break;
  }
 }
 if(idd < 0) return {};
 auto orient_out= [&](int a, int b, int c, int opp) {
  std::array<int, 3> f= {a, b, c};
  if(orient(ps[a], ps[b], ps[c], ps[opp]) > 0) std::swap(f[1], f[2]);
  return f;
 };
 std::vector<Face> faces;
 std::vector<int> alive;
 auto add_face= [&](int u, int v, int w) {
  const P& a= ps[u];
  const P& b= ps[v];
  const P& c= ps[w];
  const i128 ux= (i128)b[0] - a[0], uy= (i128)b[1] - a[1], uz= (i128)b[2] - a[2];
  const i128 vx= (i128)c[0] - a[0], vy= (i128)c[1] - a[1], vz= (i128)c[2] - a[2];
  Face f;
  f.v[0]= u, f.v[1]= v, f.v[2]= w;
  f.nb[0]= f.nb[1]= f.nb[2]= -1;
  f.nx= uy * vz - uz * vy;
  f.ny= uz * vx - ux * vz;
  f.nz= ux * vy - uy * vx;
  f.alive= true;
  f.pos= (int)alive.size();
  const int id= (int)faces.size();
  faces.push_back(f);
  alive.push_back(id);
  return id;
 };
 auto side= [&](const Face& f, const P& q) -> i128 {
  const P& a= ps[f.v[0]];
  return f.nx * ((i128)q[0] - a[0]) + f.ny * ((i128)q[1] - a[1]) + f.nz * ((i128)q[2] - a[2]);
 };
 auto erase_face= [&](int id) {
  faces[id].alive= false;
  const int p= faces[id].pos, last= alive.back();
  alive[p]= last;
  faces[last].pos= p;
  alive.pop_back();
 };
 const std::array<int, 3> init[4]= {
  orient_out(ia, ib, ic, idd),
  orient_out(ia, ib, idd, ic),
  orient_out(ia, ic, idd, ib),
  orient_out(ib, ic, idd, ia),
 };
 int init_id[4];
 for(int i= 0; i < 4; ++i) init_id[i]= add_face(init[i][0], init[i][1], init[i][2]);
 for(int a= 0; a < 4; ++a) {
  for(int e= 0; e < 3; ++e) {
   const int u= faces[init_id[a]].v[e], v= faces[init_id[a]].v[(e + 1) % 3];
   for(int b= 0; b < 4; ++b) {
    if(b == a) continue;
    for(int e2= 0; e2 < 3; ++e2) {
     if(faces[init_id[b]].v[e2] == v && faces[init_id[b]].v[(e2 + 1) % 3] == u) faces[init_id[a]].nb[e]= init_id[b];
    }
   }
  }
 }
 std::vector<int> ins;
 for(int i= 0; i < m; ++i) {
  if(i != ia && i != ib && i != ic && i != idd) ins.push_back(i);
 }
 std::vector<int> vis_stamp(faces.size(), 0);
 std::vector<int> hor_start(m, -1), touched, vis, cyc, new_ids;
 std::vector<Hor> hor;
 int stamp= 0;
 for(const int p : ins) {
  vis.clear();
  for(const int id : alive) {
   if(side(faces[id], ps[p]) > 0) vis.push_back(id);
  }
  if(vis.empty()) continue;
  ++stamp;
  for(const int id : vis) vis_stamp[id]= stamp;
  hor.clear();
  for(const int id : vis) {
   const Face& f= faces[id];
   for(int e= 0; e < 3; ++e) {
    const int u= f.v[e], v= f.v[(e + 1) % 3];
    const int g= f.nb[e];
    if(g >= 0 && faces[g].alive && vis_stamp[g] == stamp) continue;
    hor.push_back({u, v, g});
   }
  }
  const int k= (int)hor.size();
  touched.clear();
  for(int i= 0; i < k; ++i) hor_start[hor[i].u]= i, touched.push_back(hor[i].u);
  cyc.clear();
  int cur= 0;
  for(int t= 0; t < k; ++t) {
   cyc.push_back(cur);
   cur= hor_start[hor[cur].v];
  }
  for(const int x : touched) hor_start[x]= -1;
  for(const int id : vis) erase_face(id);
  new_ids.resize(k);
  for(int i= 0; i < k; ++i) {
   const Hor& h= hor[cyc[i]];
   new_ids[i]= add_face(h.u, h.v, p);
   vis_stamp.push_back(0);
  }
  for(int i= 0; i < k; ++i) {
   const Hor& h= hor[cyc[i]];
   const int id= new_ids[i];
   faces[id].nb[0]= h.g;
   Face& g= faces[h.g];
   for(int e= 0; e < 3; ++e) {
    if(g.v[e] == h.v && g.v[(e + 1) % 3] == h.u) g.nb[e]= id;
   }
   const int j= (i + 1 == k) ? 0 : i + 1, jp= (i == 0) ? k - 1 : i - 1;
   faces[id].nb[1]= new_ids[j];
   faces[id].nb[2]= new_ids[jp];
  }
 }
 // 共平面の面をまとめ、共平面の点の 2 次元凸包で三角形に分け直す。
 std::vector<char> used(faces.size(), 0);
 std::vector<int> stack, verts, mark(m, 0), order2;
 int mstamp= 0;
 std::vector<std::array<int, 3>> res;
 for(int fid= 0; fid < (int)faces.size(); ++fid) {
  if(!faces[fid].alive || used[fid]) continue;
  const int sa= faces[fid].v[0], sb= faces[fid].v[1], sc= faces[fid].v[2];
  used[fid]= 1;
  stack.clear(), stack.push_back(fid);
  verts.clear();
  ++mstamp;
  while(!stack.empty()) {
   const int id= stack.back();
   stack.pop_back();
   for(int e= 0; e < 3; ++e) {
    const int vv= faces[id].v[e];
    if(mark[vv] != mstamp) mark[vv]= mstamp, verts.push_back(vv);
   }
   for(int e= 0; e < 3; ++e) {
    const int nid= faces[id].nb[e];
    if(nid < 0 || !faces[nid].alive || used[nid]) continue;
    const Face& nf= faces[nid];
    if(orient(ps[sa], ps[sb], ps[sc], ps[nf.v[0]]) == 0 && orient(ps[sa], ps[sb], ps[sc], ps[nf.v[1]]) == 0 &&
       orient(ps[sa], ps[sb], ps[sc], ps[nf.v[2]]) == 0) {
     used[nid]= 1;
     stack.push_back(nid);
    }
   }
  }
  const P& pa= ps[sa];
  const P& pb= ps[sb];
  const P& pc= ps[sc];
  const i128 ux= (i128)pb[0] - pa[0], uy= (i128)pb[1] - pa[1], uz= (i128)pb[2] - pa[2];
  const i128 vx= (i128)pc[0] - pa[0], vy= (i128)pc[1] - pa[1], vz= (i128)pc[2] - pa[2];
  const i128 nx= uy * vz - uz * vy, ny= uz * vx - ux * vz, nz= ux * vy - uy * vx;
  int axis;
  if(abs128(nx) >= abs128(ny) && abs128(nx) >= abs128(nz)) axis= 0;
  else if(abs128(ny) >= abs128(nz)) axis= 1;
  else axis= 2;
  const i128 sign= axis == 0 ? nx : axis == 1 ? ny : nz;
  auto proj= [&](int id) -> std::pair<i64, i64> {
   if(axis == 0) return {ps[id][1], ps[id][2]};
   if(axis == 1) return {ps[id][2], ps[id][0]};
   return {ps[id][0], ps[id][1]};
  };
  order2= verts;
  std::sort(order2.begin(), order2.end(), [&](int a, int b) {
   const auto p1= proj(a), p2= proj(b);
   if(p1 != p2) return p1 < p2;
   return a < b;
  });
  auto cr= [&](int o, int a, int b) -> i128 {
   const auto po= proj(o), qa= proj(a), qb= proj(b);
   const i128 val= (i128)(qa.first - po.first) * (qb.second - po.second) - (i128)(qa.second - po.second) * (qb.first - po.first);
   return sign > 0 ? val : -val;
  };
  std::vector<int> h(2 * order2.size());
  int hk= 0;
  for(const int id : order2) {
   while(hk >= 2 && cr(h[hk - 2], h[hk - 1], id) <= 0) --hk;
   h[hk++]= id;
  }
  for(int t= (int)order2.size() - 2, lim= hk + 1; t >= 0; --t) {
   const int id= order2[t];
   while(hk >= lim && cr(h[hk - 2], h[hk - 1], id) <= 0) --hk;
   h[hk++]= id;
  }
  h.resize(hk - 1);
  if(h.size() < 3) continue;
  for(size_t t= 1; t + 1 < h.size(); ++t) res.push_back({orig[h[0]], orig[h[t]], orig[h[t + 1]]});
 }
 return res;
}
