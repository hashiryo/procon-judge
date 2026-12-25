// NeoLibrary の DSUonTree (neo/base/engine/tree/DSUonTree.hpp) を使う。問題文の擬似コードで親 p と色 c を復元し、
// 部分木ごとに色の個数の最大 m_i と、その最大を持つ色の数 k_i を求め、Σ (m_i xor i) * (k_i xor i) mod 998244353 を出す。
// 入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/tree/Tree.hpp"
#include "neo/base/engine/tree/DSUonTree.hpp"
int main() {
  constexpr long long MOD = 998244353;
  constexpr long long MASK31 = (1LL << 31) - 1;
  Scanner in;
  Printer out;
  int n, m, f;
  long long seed;
  in >> n >> seed >> m >> f;
  std::vector<int> q(std::size_t(m) + 1, 0), d(std::size_t(m) + 1, 0);
  for (int i = 2; i <= m; ++i) in >> q[i];
  for (int i = 1; i <= m; ++i) in >> d[i];
  std::vector<int> par(n, -1), color(n, 0);
  long long state = seed;
  for (int i = 2; i <= n; ++i) {
    const int pi = i <= m ? q[i] : int(state % (i - 1)) + 1;
    par[i - 1] = pi - 1;
    state = (state * 1103515245LL + 12345) & MASK31;
  }
  for (int i = 1; i <= n; ++i) {
    color[i - 1] = i <= m ? d[i] : int(state % f) + 1;
    state = (state * 1103515245LL + 12345) & MASK31;
  }
  Tree tree(par);
  DSUonTree dsu(tree);
  std::vector<int> cnt(n + 1, 0), freq(n + 1, 0);
  freq[0] = n;
  int mx = 0;
  long long answer = 0;
  auto add = [&](int v) {
    const int c = color[v], old = cnt[c];
    --freq[old], ++freq[old + 1], cnt[c] = old + 1;
    if (old + 1 > mx) mx = old + 1;
  };
  auto remove = [&](int v) {
    const int c = color[v], old = cnt[c];
    --freq[old], ++freq[old - 1], cnt[c] = old - 1;
    if (old == mx && freq[old] == 0) --mx;
  };
  auto solve = [&](int v) {
    const long long i = v + 1;
    answer = (answer + (long long)(mx ^ int(i)) * (freq[mx] ^ int(i))) % MOD;
  };
  dsu.run(add, remove, solve);
  out << answer << '\n';
}
