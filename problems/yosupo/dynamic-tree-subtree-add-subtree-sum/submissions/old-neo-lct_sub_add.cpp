#include <vector>
// 比べる相手。NeoLibrary の 2027-01-02 までの SubtreeAddLinkCutTree (_shared/old-neo/SubtreeAddLinkCutTree.hpp に写し) を使う。
#include "_shared/dyntree/io.hpp"
#include "_shared/old-neo/SubtreeAddLinkCutTree.hpp"

struct AddSum {
  using T = long long;
  using E = long long;
  using commute = void;
  using cp_commute = void;
  static T ti() { return 0; }
  static T op(T a, T b) { return a + b; }
  static T inv(T a) { return -a; }
  static void mp(T &v, E e, int len) { v += e * (long long)len; }
  static void cp(E &pre, E suf) { pre += suf; }
  static E inve(E e) { return -e; }
};

int main() {
  FastIn in;
  FastOut out;
  int n = in.read_int(), q = in.read_int();
  std::vector<long long> a(n);
  for (int i = 0; i < n; ++i) a[i] = (long long)in.read_u64();
  std::vector<std::pair<int, int>> es(n - 1);
  for (auto &[u, v] : es) u = in.read_int(), v = in.read_int();
  old_neo::SubtreeAddLinkCutTree<AddSum> lct(n, es, a);
  for (int qi = 0; qi < q; ++qi) {
    int t = in.read_int();
    if (t == 0) {
      int u = in.read_int(), v = in.read_int(), w = in.read_int(), x = in.read_int();
      lct.cut(u, v), lct.link(w, x);
    } else if (t == 1) {
      int v = in.read_int(), p = in.read_int();
      long long x = (long long)in.read_u64();
      lct.apply_subtree(v, p, x);
    } else {
      int v = in.read_int(), p = in.read_int();
      out.write_ll(lct.prod_subtree(v, p)), out.nl();
    }
  }
}
