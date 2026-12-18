#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/algo/compute/geo/half_plane_intersection.hpp"
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/geo/intersection_area.hpp"
using namespace std;
// 円の和集合の面積を、パワーダイアグラムのセルで求める。O(N^2 log N)。
// 円 i のセルを中心 o_i を引いた相対座標 y で作り (壁 2 y . d <= |d|^2 + r_i^2 - r_j^2、d = o_j - o_i)、
// 円 i の外接正方形 (|y.x|, |y.y| <= r_i) で切る。円 i とセル i の共通部分の面積を intersection_area で
// 出して足す。セルの内部は重ならず、和集合の各点はその点のセルの円の中に入るので、和が面積になる。
// 壁は相対座標で作り、半平面交差には sgn の絶対値の EPS に負けないよう 2^16 倍した座標を渡す。
// 同じ円は添字の最小の 1 つだけがセルを持つ。同じ中心で半径の違う円は大きい方がセルを持つ。
template <class R> R union_of_circles_area_cells(const std::vector<Circle<R>>& cs) {
  using P= Point<R>;
  const int n= (int)cs.size();
  constexpr int shift= 16;
  const R scale= (R)(1ULL << shift), inv_scale= 1 / scale;
  R ans= 0;
  for(int i= 0; i < n; ++i) {
    const R ri= cs[i].r;
    if(!(ri > 0)) continue;  // 半径 0 の円は面積を持たない。
    const P oi= cs[i].o;
    const R wi= ri * ri;
    bool hidden= false;
    std::vector<Line<R>> ls;
    ls.reserve(n + 4);
    for(int j= 0; j < n; ++j) {
      if(j == i) continue;
      if(cs[j].o == oi) {
        const R wj= cs[j].r * cs[j].r;
        if(wj > wi || (wj == wi && j < i)) {
          hidden= true;
          break;
        }
        continue;
      }
      const P d0= cs[j].o - oi;
      const R dd= (R)norm2(d0);
      const R c= dd + wi - cs[j].r * cs[j].r;
      // 点は scale 倍、向きはそのまま (Y は scale 倍した相対座標)。
      ls.emplace_back(d0 * (scale * c / (2 * dd)), !d0);
    }
    if(hidden) continue;
    // 円 i の外接正方形 (反時計回り、相対座標)。
    const P sq[4] = {{-ri, -ri}, {ri, -ri}, {ri, ri}, {-ri, ri}};
    for(int k= 0; k < 4; ++k) ls.emplace_back(sq[k] * scale, sq[(k + 1) % 4] - sq[k]);
    const Convex<R> cell= half_plane_intersection(std::move(ls));
    if(cell.size() < 3) continue;
    // 面積 0 の退化のセルは共通部分を持たない。
    R a2= 0;
    for(int k= 0; k < (int)cell.size(); ++k) {
      const P a= cell[k] - cell[0], b= cell[(k + 1) % cell.size()] - cell[0];
      a2+= a.x * b.y - a.y * b.x;
    }
    // box (外接正方形) の面積の 1e-12 倍以下なら空とみなす。
    const R tol= 1e-12 * 8 * ri * ri * scale * scale;
    if(a2 > -tol && a2 < tol) continue;
    std::vector<P> poly;
    poly.reserve(cell.size());
    for(const auto& v: cell) poly.emplace_back(v * inv_scale);
    ans+= intersection_area(Circle<R>(P{0, 0}, ri), Polygon<R>(poly));
  }
  return ans;
}
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using R= long double;
 int N;
 cin >> N;
 vector<Circle<R>> cs(N);
 for(auto& c: cs) cin >> c.o >> c.r;
 cout << fixed << setprecision(10) << union_of_circles_area_cells(cs) << '\n';
 return 0;
}
