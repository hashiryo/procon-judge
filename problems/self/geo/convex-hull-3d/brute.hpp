#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>
// 愚直解 (crosscheck 用)。4 点の組の総当たりではなく、3 点の組 (O(N^3)) ごとにすべての点が
// 片側にあるかを見て支持平面を集め (O(N^4))、平面ごとに共平面の点の 2 次元凸包を作って扇形に
// 三角形分割する。小さい入力だけに使う。
namespace convex_hull_3d_brute_internal {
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
}  // namespace convex_hull_3d_brute_internal
inline std::vector<std::array<int, 3>> run(const std::vector<std::array<long long, 3>>& src) {
 using namespace convex_hull_3d_brute_internal;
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
 const int n= (int)ps.size();
 if(n < 4) return {};
 int a0= 0, b0= 1, c0= -1;
 for(int i= 2; i < n; ++i) {
  if(non_collinear(ps[a0], ps[b0], ps[i])) {
   c0= i;
   break;
  }
 }
 if(c0 < 0) return {};
 bool coplanar_all= true;
 for(int i= 0; i < n; ++i) {
  if(orient(ps[a0], ps[b0], ps[c0], ps[i]) != 0) {
   coplanar_all= false;
   break;
  }
 }
 if(coplanar_all) return {};
 struct Plane {
  int a, b, c;
 };
 std::vector<Plane> planes;
 for(int i= 0; i < n; ++i) {
  for(int j= i + 1; j < n; ++j) {
   for(int k= j + 1; k < n; ++k) {
    if(!non_collinear(ps[i], ps[j], ps[k])) continue;
    bool pos= false, neg= false;
    for(int t= 0; t < n; ++t) {
     const i128 s= orient(ps[i], ps[j], ps[k], ps[t]);
     if(s > 0) pos= true;
     else if(s < 0) neg= true;
     if(pos && neg) break;
    }
    if(pos && neg) continue;
    int a= i, b= j, c= k;
    if(pos) std::swap(b, c);
    bool dup= false;
    for(const Plane& pl : planes) {
     if(orient(ps[pl.a], ps[pl.b], ps[pl.c], ps[i]) == 0 && orient(ps[pl.a], ps[pl.b], ps[pl.c], ps[j]) == 0 &&
        orient(ps[pl.a], ps[pl.b], ps[pl.c], ps[k]) == 0) {
      dup= true;
      break;
     }
    }
    if(!dup) planes.push_back({a, b, c});
   }
  }
 }
 std::vector<std::array<int, 3>> res;
 for(const Plane& pl : planes) {
  const P& pa= ps[pl.a];
  const P& pb= ps[pl.b];
  const P& pc= ps[pl.c];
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
  std::vector<int> ids;
  for(int t= 0; t < n; ++t) {
   if(orient(pa, pb, pc, ps[t]) == 0) ids.push_back(t);
  }
  std::sort(ids.begin(), ids.end(), [&](int x, int y) {
   const auto px= proj(x), py= proj(y);
   if(px != py) return px < py;
   return x < y;
  });
  auto cr= [&](int o, int a, int b) -> i128 {
   const auto po= proj(o), qa= proj(a), qb= proj(b);
   const i128 v= (i128)(qa.first - po.first) * (qb.second - po.second) - (i128)(qa.second - po.second) * (qb.first - po.first);
   return sign > 0 ? v : -v;
  };
  std::vector<int> h(2 * ids.size());
  int k= 0;
  for(const int id : ids) {
   while(k >= 2 && cr(h[k - 2], h[k - 1], id) <= 0) --k;
   h[k++]= id;
  }
  for(int t= (int)ids.size() - 2, lim= k + 1; t >= 0; --t) {
   const int id= ids[t];
   while(k >= lim && cr(h[k - 2], h[k - 1], id) <= 0) --k;
   h[k++]= id;
  }
  h.resize(k - 1);
  if(h.size() < 3) continue;
  for(size_t t= 1; t + 1 < h.size(); ++t) res.push_back({orig[h[0]], orig[h[t]], orig[h[t + 1]]});
 }
 return res;
}
