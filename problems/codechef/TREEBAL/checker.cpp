// codechef-TREEBAL のチェッカ。答えの辺の費用は 1 つに決まらないので、提出の出力が
// 正しいかを次の 3 つで見る。
//   1. 報告した最小費用が、参照実装の最小費用 (期待出力の各行の先頭) と等しい。
//   2. 変えたあとの辺の費用 X について、sum D_e |X_e - C_e| が報告した費用と等しい。
//   3. 根からすべての葉への費用の和が、すべて等しい (X は負でもよい)。
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

namespace {
bool read_ll(FILE* f, long long& x) { return fscanf(f, "%lld", &x) == 1; }

bool check_case(FILE* in, FILE* act, FILE* exp) {
  long long nn;
  if (!read_ll(in, nn)) return false;
  const int n = static_cast<int>(nn);
  std::vector<int> u(n - 1), v(n - 1), c(n - 1), d(n - 1);
  std::vector<std::vector<std::pair<int, int>>> adj(n);
  for (int i = 0; i < n - 1; ++i) {
    long long uu, vv, cc, dd;
    if (!read_ll(in, uu) || !read_ll(in, vv) || !read_ll(in, cc) || !read_ll(in, dd)) return false;
    u[i] = static_cast<int>(uu) - 1, v[i] = static_cast<int>(vv) - 1;
    c[i] = static_cast<int>(cc), d[i] = static_cast<int>(dd);
    adj[u[i]].push_back({v[i], i});
    adj[v[i]].push_back({u[i], i});
  }
  long long expected_cost;
  if (!read_ll(exp, expected_cost)) {
    fprintf(stderr, "期待出力に最小費用がありません\n");
    return false;
  }
  long long got_cost;
  if (!read_ll(act, got_cost)) {
    fprintf(stderr, "最小費用がありません\n");
    return false;
  }
  if (got_cost != expected_cost) {
    fprintf(stderr, "最小費用が違います: 期待 %lld、実際 %lld\n", expected_cost, got_cost);
    return false;
  }
  std::vector<long long> x(n - 1);
  for (int i = 0; i < n - 1; ++i) {
    if (!read_ll(act, x[i])) {
      fprintf(stderr, "辺 %d の費用がありません\n", i + 1);
      return false;
    }
  }
  long long cost = 0;
  for (int i = 0; i < n - 1; ++i) cost += static_cast<long long>(d[i]) * std::llabs(x[i] - c[i]);
  if (cost != got_cost) {
    fprintf(stderr, "報告した費用 %lld と、辺の費用から計算した %lld が違います\n", got_cost, cost);
    return false;
  }
  // 根から葉への和を求める。
  std::vector<int> par(n, -2), par_edge(n, -1), order;
  order.push_back(0);
  par[0] = -1;
  for (int i = 0; i < static_cast<int>(order.size()); ++i) {
    const int a = order[i];
    for (auto [b, e] : adj[a]) {
      if (b == par[a]) continue;
      par[b] = a;
      par_edge[b] = e;
      order.push_back(b);
    }
  }
  if (static_cast<int>(order.size()) != n) {
    fprintf(stderr, "入力の辺が木になっていません\n");
    return false;
  }
  std::vector<long long> dist(n, 0);
  std::vector<char> has_child(n, false);
  for (int i = 1; i < static_cast<int>(order.size()); ++i) {
    const int a = order[i];
    dist[a] = dist[par[a]] + x[par_edge[a]];
    has_child[par[a]] = true;
  }
  long long leaf_sum = 0;
  bool first = true;
  for (int a = 0; a < n; ++a) {
    if (has_child[a]) continue;
    if (first)
      leaf_sum = dist[a], first = false;
    else if (dist[a] != leaf_sum) {
      fprintf(stderr, "根から葉 %d までの和が %lld で、ほかの葉の %lld と違います\n", a + 1,
              dist[a], leaf_sum);
      return false;
    }
  }
  return true;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 4) {
    fprintf(stderr, "使い方: checker <入力> <提出の出力> <期待出力>\n");
    return 1;
  }
  FILE* in = fopen(argv[1], "r");
  FILE* act = fopen(argv[2], "r");
  FILE* exp = fopen(argv[3], "r");
  if (!in || !act || !exp) {
    fprintf(stderr, "ファイルを開けません\n");
    return 1;
  }
  long long t;
  if (!read_ll(in, t)) {
    fprintf(stderr, "入力に T がありません\n");
    return 1;
  }
  for (long long tc = 0; tc < t; ++tc)
    if (!check_case(in, act, exp)) {
      fprintf(stderr, "テストケース %lld で止まりました\n", tc + 1);
      return 1;
    }
  // 余分なトークンが無いことを確かめる。
  long long extra;
  if (fscanf(act, "%lld", &extra) == 1) {
    fprintf(stderr, "出力に余分な数があります: %lld\n", extra);
    return 1;
  }
  return 0;
}
