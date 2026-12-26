#include <vector>
#include "_shared/dyntree/io.hpp"
#include "neo/base/ds/tree/LinkCutTree.hpp"

constexpr unsigned MOD = 998244353;
struct CompM {
 using T = std::pair<unsigned, unsigned>;  // f(x) = a x + b
 static T ti() { return {1, 0}; }
 // f を先に、g をあとに当てる。
 static T op(const T& f, const T& g) {
  return {unsigned((unsigned long long)g.first * f.first % MOD), unsigned(((unsigned long long)g.first * f.second + g.second) % MOD)};
 }
};

int main() {
 FastIn in;
 FastOut out;
 int n = in.read_int(), q = in.read_int();
 std::vector<CompM::T> a(n);
 for (auto& [c, d] : a) c = in.read_u32(), d = in.read_u32();
 std::vector<std::pair<int, int>> es(n - 1);
 for (auto& [u, v] : es) u = in.read_int(), v = in.read_int();
 LinkCutTree<CompM> lct(n, es, a);
 for (int qi = 0; qi < q; ++qi) {
  int t = in.read_int();
  if (t == 0) {
   int u = in.read_int(), v = in.read_int(), w = in.read_int(), x = in.read_int();
   lct.cut(u, v), lct.link(w, x);
  } else if (t == 1) {
   int p = in.read_int();
   unsigned c = in.read_u32(), d = in.read_u32();
   lct.set(p, {c, d});
  } else {
   int u = in.read_int(), v = in.read_int();
   unsigned x = in.read_u32();
   auto f = lct.prod(u, v);
   out.write_u64(((unsigned long long)f.first * x + f.second) % MOD);
   out.nl();
  }
 }
}
