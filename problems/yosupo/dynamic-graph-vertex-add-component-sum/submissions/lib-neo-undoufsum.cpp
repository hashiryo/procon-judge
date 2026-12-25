// NeoLibrary の時間の上のセグ木 (neo/base/engine/query/offline_lifetimes.hpp) と、巻き戻せる成分和の
// union-find (neo/base/ds/set/UndoableUnionFindSum.hpp) で、動的連結性の成分和を答える。
// 辺の link と cut を寿命 [link の時刻, cut の時刻) の要素にし、頂点への加算は、以後ずっと効くので
// 寿命 [加算の時刻, q) の要素にする。どちらも UndoableUnionFindSum に載せ、DFS の節の出入りで
// 足して戻す。初期値は全時刻で生きるので、DFS の前に 1 回だけ足す。
#include <cstdio>
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/set/UndoableUnionFindSum.hpp"
#include "neo/base/engine/query/offline_lifetimes.hpp"

namespace {
// 戻せる構造に渡す要素。kind 0 は辺 (u, v) を張る、1 は頂点 u に v を足す。
struct Event {
 int kind, u, v;
};
struct SegTimeSum {
 UndoableUnionFindSum<long long> uf;
 explicit SegTimeSum(int n): uf(n) {}
 void add(const Event &e) {
  if(e.kind) uf.add(e.u, e.v);
  else uf.unite(e.u, e.v);
 }
 int time() const { return uf.time(); }
 void rollback(int t) { uf.rollback(t); }
 long long component_sum(int v) const { return uf.component_sum(v); }
};
// 辺 (u, v) から link の時刻を引く、2 の冪の大きさの開番地法の表。消した跡は墓標にして、張り直しで使う。
class LinkTable {
 std::vector<unsigned long long> key;
 std::vector<int> val;
 unsigned long long mask;
 int shift;
 static constexpr unsigned long long TOMB = ~0ull;
 std::size_t slot(unsigned long long k) const { return std::size_t((k * 0x9E3779B97F4A7C15ull) >> shift); }

 public:
 explicit LinkTable(int links) {
  unsigned long long cap = 4;
  int sh = 62;
  while(cap < (unsigned long long)links * 2) cap <<= 1, --sh;
  mask = cap - 1, shift = sh;
  key.assign(cap, 0);
  val.assign(cap, 0);
 }
 static unsigned long long edge_key(unsigned u, unsigned v) {
  if(u > v) std::swap(u, v);
  return (unsigned long long)(u + 1) << 32 | (v + 1);
 }
 void insert(unsigned long long k, int t) {
  std::size_t h = slot(k), tomb = mask + 1;
  while(key[h]) {
   if(key[h] == TOMB && tomb == mask + 1) tomb = h;
   h = (h + 1) & mask;
  }
  if(tomb <= mask) h = tomb;
  key[h] = k, val[h] = t;
 }
 int erase(unsigned long long k) {
  std::size_t h = slot(k);
  while(key[h] != k) h = (h + 1) & mask;
  key[h] = TOMB;
  return val[h];
 }
};
}  // namespace

signed main() {
 int n, q;
 must_scan(scanf("%d %d", &n, &q), 2);
 vector<long long> a(n);
 for(int i= 0; i < n; ++i) must_scan(scanf("%lld", &a[i]), 1);
 vector<unsigned> kind(q), uu(q), vv(q, 0);
 int links = 0, adds = 0;
 for(int t = 0; t < q; ++t) {
  must_scan(scanf("%u %u", &kind[t], &uu[t]), 2);
  if(kind[t] != 3) must_scan(scanf("%u", &vv[t]), 1);
  links += kind[t] == 0, adds += kind[t] == 2;
 }
 // 辺の消える時刻。cut が来なければ q。
 LinkTable tab(links);
 vector<int> death(q, q);
 for(int t = 0; t < q; ++t) {
  if(kind[t] == 0) tab.insert(LinkTable::edge_key(uu[t], vv[t]), t);
  else if(kind[t] == 1) death[tab.erase(LinkTable::edge_key(uu[t], vv[t]))] = t;
 }
 vector<Timed<Event>> items;
 items.reserve(links + adds);
 for(int t = 0; t < q; ++t) {
  if(kind[t] == 0) items.push_back({t, death[t], Event{0, (int)uu[t], (int)vv[t]}});
  else if(kind[t] == 2) items.push_back({t, q, Event{1, (int)uu[t], (int)vv[t]}});
 }
 vector<TimedAsk<int>> asks;
 asks.reserve(q - links - adds);
 for(int t = 0; t < q; ++t)
  if(kind[t] == 3) asks.push_back({t, (int)uu[t]});
 SegTimeSum seg(n);
 // 初期値は全時刻で生きているので、DFS の前に足しておく (rollback は DFS の中の分しか戻さない)。
 for(int i= 0; i < n; ++i) seg.add(Event{1, i, (int)a[i]});
 auto ans = offline_lifetimes(q, seg, [](SegTimeSum &st, const Event &e) { st.add(e); }, items, asks, [](const SegTimeSum &st, int v) { return st.component_sum(v); });
 print_all(ans);
}
