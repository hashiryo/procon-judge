#pragma once
// 参照実装。NeoLibrary も共通ヘッダも読まないので、ライブラリを直しても期待出力は変わらない。
// 局面 (位置, 手番) を 2 n 個並べ、位置 0 の局面を終局 (手番の負け) として、逆引きをその場で回す幅優先で勝敗を決める。
#include <utility>
#include <vector>

struct Solver {
  int n;
  std::vector<int> mv[2];
  std::vector<int> ans;

  Solver(int n, std::vector<int> rick, std::vector<int> morty) : n(n) {
    mv[0] = std::move(rick), mv[1] = std::move(morty);
  }

  void run() {
    std::vector<signed char> res(2 * n, 0);
    std::vector<int> rem(2 * n, 0), que(2 * n);
    int qh = 0, qt = 0;
    for (int p = 0; p < 2; ++p) {
      for (int x = 1; x < n; ++x) rem[p * n + x] = int(mv[p].size());
      res[p * n] = -1;
      que[qt++] = p * n;
    }
    while (qh < qt) {
      const int v = que[qh++];
      const bool morty_turn = v >= n;
      const int x = morty_turn ? v - n : v;
      const int base = morty_turn ? 0 : n;
      const std::vector<int> &ms = morty_turn ? mv[0] : mv[1];
      for (const int s : ms) {
        int y = x - s;
        if (y < 0) y += n;
        if (y == 0) continue;
        const int u = base + y;
        if (res[u] != 0) continue;
        if (res[v] < 0) res[u] = 1, que[qt++] = u;
        else if (--rem[u] == 0) res[u] = -1, que[qt++] = u;
      }
    }
    ans.clear();
    ans.reserve(2 * (n - 1));
    for (int x = 1; x < n; ++x) ans.push_back(res[x]), ans.push_back(res[n + x]);
  }

  const std::vector<int> &answer() const { return ans; }
};
