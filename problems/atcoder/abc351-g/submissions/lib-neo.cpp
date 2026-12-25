// ABC351 G (Hash on Tree) を NeoLibrary の StaticTopTree で解く。
// f(v) = A_v + prod_{c in C(v)} f(c) (葉は f(v) = A_v) を、重い道に沿って 1 次関数 x -> a x + b の合成にする。
// x は道の下端の重い子から入る値。葉の頂点クラスタは a = 0 で下の値を使わず (f = A_v)、子を持つ頂点は
// a = 軽い子の f の積、b = A_v。道の下端は x = 1 (重い子が無いときの空の積) で評すと根の f になる。
// 頂点の値の書き換えは stt.update(v) で根まで O(log N)。1 問 O((N + Q) log N)。
#include "pj.hpp"

#include <array>
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/engine/tree/StaticTopTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;

using Z = ZMod<998244353>;

struct Path {
  Z a, b;  // 上端の値 = a x + b (x は下端の下から入る値)
};
using Point = Z;  // 軽い子の f の積

int main() {
  int n, q;
  in >> n >> q;
  std::vector<std::array<int, 2>> edges(n - 1);
  for (int i = 1; i < n; ++i) {
    int p;
    in >> p;
    edges[i - 1] = {p - 1, i};
  }
  std::vector<Z> a(n);
  for (auto &x : a) {
    u32 t;
    in >> t;
    x = Z(t);
  }
  auto vertex = [&](int v) { return Path{Z(0), a[v]}; };
  auto compress = [](const Path &up, const Path &down) { return Path{up.a * down.a, up.a * down.b + up.b}; };
  auto rake = [](const Point &l, const Point &r) { return l * r; };
  auto add_edge = [](const Path &p, int) { return p.a + p.b; };
  auto add_vertex = [&](const Point &p, int v) { return Path{p, a[v]}; };
  auto stt = make_static_top_tree<Path, Point>(n, edges, 0, vertex, compress, rake, add_edge, add_vertex, Point(1));

  std::vector<u32> ans(q);
  for (int i = 0; i < q; ++i) {
    int v;
    u32 x;
    in >> v >> x;
    a[v - 1] = Z(x);
    stt.update(v - 1);
    ans[i] = (stt.root().a + stt.root().b).val();
  }
  print_all(ans);
  return 0;
}
