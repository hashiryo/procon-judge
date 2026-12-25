// abc472-e の愚直解。頂点の少ない入力で、各頂点を最小の頂点とする単純な閉路を深さ優先で全部探し、
// 長さが 3 以上の奇数になるものを 1 つ出す。深さの偶奇の塗り分けは使わないので、提出とは別の考え方になる。
// N <= 7 くらいの小さい入力でだけ使う。
#include <cstdio>
#include <vector>

namespace {
int n;
std::vector<std::vector<int>> adj;
std::vector<int> path, answer;
std::vector<char> used;

bool dfs(int start, int u) {
  for (int v : adj[u]) {
    if (v == start) {
      if (path.size() >= 3 && path.size() % 2 == 1) {
        answer = path;
        return true;
      }
    } else if (v > start && !used[v]) {
      used[v] = 1;
      path.push_back(v);
      if (dfs(start, v)) return true;
      path.pop_back();
      used[v] = 0;
    }
  }
  return false;
}
}  // namespace

int main() {
  int t;
  if (scanf("%d", &t) != 1) return 1;
  for (int ti = 0; ti < t; ++ti) {
    int m;
    if (scanf("%d %d", &n, &m) != 2) return 1;
    adj.assign(n, {});
    for (int i = 0; i < m; ++i) {
      int a, b;
      if (scanf("%d %d", &a, &b) != 2) return 1;
      --a, --b;
      adj[a].push_back(b);
      adj[b].push_back(a);
    }
    answer.clear();
    for (int s = 0; s < n && answer.empty(); ++s) {
      path.assign(1, s);
      used.assign(n, 0);
      used[s] = 1;
      dfs(s, s);
    }
    if (answer.empty()) {
      puts("-1");
    } else {
      printf("%zu\n", answer.size());
      for (size_t i = 0; i < answer.size(); ++i) printf("%d%c", answer[i] + 1, i + 1 == answer.size() ? '\n' : ' ');
    }
  }
}
