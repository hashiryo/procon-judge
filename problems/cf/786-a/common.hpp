#pragma once
// ライブラリを読む提出が共有する下ごしらえ。
// 局面は (位置, 手番) の 2 n 個で、番号は p * n + x (p = 0 が Rick、1 が Morty、x は位置 0..n-1)。
// 位置 0 の局面は動けないので終局 (手番の負け)。位置 x != 0 の局面からは、手番の人の手 s (1..n-1) で
// ((x + s) % n, 相手) へ進む。辺は最悪で 2 (n - 1)^2 (~ 10^8) 本になるので、隣は関数で渡す口を使う。
// 逆引きは、局面 v = (p, x) へ入る辺の始点 u = (1 - p, (x - s) mod n) を、相手 (1 - p) の手 s を回して列挙する。
// 位置 0 の局面には出る辺が無いので、始点が位置 0 になる辺は飛ばす。ここは計測区間の外で作る。
#include <utility>
#include "pj.hpp"

struct BerzerkState {
  int n;
  vector<int> moves[2];    // moves[0] が Rick の手、moves[1] が Morty の手
  vector<int> out_degree;  // 2 n 個。位置 0 の局面は 0、それ以外は手番の人の手の数

  BerzerkState(int n, vector<int> rick, vector<int> morty) : n(n) {
    moves[0] = std::move(rick), moves[1] = std::move(morty);
    out_degree.assign(2 * n, 0);
    for (int p = 0; p < 2; ++p)
      for (int x = 1; x < n; ++x) out_degree[p * n + x] = int(moves[p].size());
  }

  // 局面 v の逆引き。v へ入る辺の始点 u ごとに f(u) を呼ぶ。
  template <class F> void operator()(int v, const F &f) const {
    const bool morty_turn = v >= n;
    const int x = morty_turn ? v - n : v;
    const int base = morty_turn ? 0 : n;
    const vector<int> &ms = morty_turn ? moves[0] : moves[1];
    for (const int s : ms) {
      int y = x - s;
      if (y < 0) y += n;
      if (y != 0) f(base + y);
    }
  }
};
