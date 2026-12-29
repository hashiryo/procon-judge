#pragma once
#include <array>
// Stern-Brocot 木の上で単調な条件 pred の境目になる分数を求める候補 (fastest.hpp の再帰で倍々にする形)。
// pred(a, b) は a/b が境目以下なら真 (小さい分数で真、大きい分数で偽) を返す。
// 返すのは {a, b, c, d} で、a/b は分子と分母がどちらも n 以下で pred が真の最大のもの (無ければ 0/1)。
// c/d は分子と分母がどちらも n 以下で pred が偽の最小のもの (無ければ 1/0)。
// pred(0, 1) と pred(1, 0) は呼ばず、pred に渡すのは既約分数だけ。
// 1 <= n < 2^63。
//
// 送り手 (c, d) を 2 倍して再帰で深く試し、戻ってきたら 1 倍を足せるかを見る。
// 上限は割り算を使わず、c <= n - a と d <= n - b で見る。
namespace sbsearch_recursive_detail {
using u64 = unsigned long long;
template <class Pred>
inline bool dfs(bool side, u64& a, u64& b, u64 c, u64 d, u64 n, const Pred& pred) {
  auto ok = [&]() {
    if (c > n - a || d > n - b) return false;
    return pred(a + c, b + d) == side;
  };
  if (!ok()) return false;
  if (!dfs(side, a, b, c + c, d + d, n, pred) || ok()) a += c, b += d;
  return true;
}
}  // namespace sbsearch_recursive_detail
template <class Pred>
inline std::array<unsigned long long, 4> sb_search_recursive(unsigned long long n, const Pred& pred) {
  using namespace sbsearch_recursive_detail;
  u64 a = 0, b = 1, c = 1, d = 0;
  while (dfs(true, a, b, c, d, n, pred) || dfs(false, c, d, a, b, n, pred)) {
  }
  return {a, b, c, d};
}
