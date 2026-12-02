#pragma once
// 時間の上のセグ木の試作。寿命つきの要素を時刻のセグ木の O(log Q) 個の節に載せ、DFS で足して問いに答え、
// 節を出るときに rollback で戻す (オフラインの削除)。構造は、足す (add) と、積んだ履歴の数 (time) と、
// time() が t だったときの状態に戻す (rollback) を持つ、戻せる構造なら何でも載る。
//   offline::Timed<X>    { int begin, end; X x; }  // [begin, end) の間だけ生きている要素
//   offline::TimedAsk<X> { int time; X x; }        // 時刻 time の問い
//   auto ans = offline_lifetimes(n_time, s, items, asks, answer);
// answer(s, ask.x) を時刻 ask.time で呼び、答えを asks の順に返す。
// 節に要素が無く、部分木に問いも無い所は降りない。再帰の深さは log2(n_time) で、n_time が 2 の冪で
// なくても ceil の深さに収まる。名前と口は仮で、採るかどうかは未定。
#include <cassert>
#include <concepts>
#include <type_traits>
#include <utility>
#include <vector>

namespace offline {
template <class X>
struct Timed {
 int begin, end;
 X x;
};
template <class X>
struct TimedAsk {
 int time;
 X x;
};
}  // namespace offline

// 仮の名前。足す (add) と、積んだ履歴の数 (time) と、time() が t だったときの状態に戻す (rollback) を持つ。
template <class S, class X>
concept Rollbackable = requires(S &s, const X &x, int t) {
 s.add(x);
 { s.time() } -> std::convertible_to<int>;
 s.rollback(t);
};

// 仮の名前。n_time 個の時刻 [0, n_time) の上で、寿命つきの要素を足して戻しながら問いに答える。
template <class S, class X, class Ask, class Answer>
auto offline_lifetimes(int n_time, S &s, const std::vector<offline::Timed<X>> &items, const std::vector<offline::TimedAsk<Ask>> &asks, const Answer &answer) {
 static_assert(Rollbackable<S, X>);
 using A = std::invoke_result_t<const Answer &, S &, const Ask &>;
 std::vector<A> ans(asks.size());
 if (asks.empty()) return ans;
 assert(n_time > 0);
 int size = 1;
 while (size < n_time) size <<= 1;
 const int nodes = 2 * size;
 // 各要素を、覆う節 (高々 2 log2(size) 個) に 1 個ずつ配る。まず節ごとの数を数え、前詰めの位置を出す。
 std::vector<int> cnt(nodes, 0);
 for (const auto &it : items) {
  assert(0 <= it.begin && it.begin <= it.end && it.end <= n_time);
  int l = it.begin + size, r = it.end + size;
  while (l < r) {
   if (l & 1) ++cnt[l++];
   if (r & 1) ++cnt[--r];
   l >>= 1, r >>= 1;
  }
 }
 // 部分木の要素数 (降りない節を決めるのに使う)。
 std::vector<int> sub = cnt;
 for (int v = size - 1; v >= 1; --v) sub[v] += sub[2 * v] + sub[2 * v + 1];
 // 節 v の要素は bucket[start[v]] から bucket[start[v + 1]] の手前まで。
 std::vector<int> start(nodes + 1, 0);
 for (int v = 0; v < nodes; ++v) start[v + 1] = start[v] + cnt[v];
 std::vector<int> bucket(start[nodes]);
 {
  std::vector<int> cur(start.begin(), start.end() - 1);
  for (int i = 0; i < (int)items.size(); ++i) {
   int l = items[i].begin + size, r = items[i].end + size;
   while (l < r) {
    if (l & 1) bucket[cur[l]++] = i, ++l;
    if (r & 1) bucket[cur[--r]++] = i;
    l >>= 1, r >>= 1;
   }
  }
 }
 // 問いを時刻ごとに並べる。head[t] は時刻 t より前の問いの数。
 std::vector<int> head(size + 1, 0);
 for (const auto &a : asks) ++head[a.time + 1];
 for (int t = 0; t < size; ++t) head[t + 1] += head[t];
 std::vector<int> ord(asks.size());
 {
  std::vector<int> cur(head.begin(), head.end() - 1);
  for (int i = 0; i < (int)asks.size(); ++i) ord[cur[asks[i].time]++] = i;
 }
 // DFS。節に入るときに time() を取り、出るときに rollback(t) で節に入る前まで戻す。
 auto dfs = [&](auto &&self, int v, int lo, int hi) -> void {
  if (sub[v] == 0 && head[hi] == head[lo]) return;
  const int t = s.time();
  for (int k = start[v]; k < start[v + 1]; ++k) s.add(items[bucket[k]].x);
  if (v >= size) {
   for (int k = head[lo]; k < head[hi]; ++k) {
    const int i = ord[k];
    ans[i] = answer(s, asks[i].x);
   }
  } else {
   const int mid = (lo + hi) >> 1;
   self(self, 2 * v, lo, mid);
   self(self, 2 * v + 1, mid, hi);
  }
  s.rollback(t);
 };
 dfs(dfs, 1, 0, size);
 return ans;
}
