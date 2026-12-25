// abc176-d の愚直解。魔法の回数 k で層に分け、k 回の魔法で行ける層のマスから 5×5 の範囲の道のマスへ飛んで
// 次の層を作り、その層の中で歩いて行けるマスを塗りつぶす。距離の小さい順に 1 頂点ずつ確定する 0-1 BFS とは
// 別の書き方になる。層の数だけ 5×5 を走査するので、小さい入力でだけ使う。
#include <cstdio>
#include <string>
#include <vector>

int main() {
  int h, w, ch, cw, dh, dw;
  if (scanf("%d %d", &h, &w) != 2) return 1;
  if (scanf("%d %d", &ch, &cw) != 2) return 1;
  if (scanf("%d %d", &dh, &dw) != 2) return 1;
  --ch, --cw, --dh, --dw;
  std::vector<std::string> g(h);
  for (int i = 0; i < h; ++i) {
    std::vector<char> buf(w + 1);
    if (scanf("%s", buf.data()) != 1) return 1;
    g[i] = buf.data();
  }
  const int sw = ch * w + cw, tw = dh * w + dw;
  std::vector<int> dist(h * w, -1);
  // cur の各マスの未訪問の隣 (上下左右) を同じ level で塗り、cur に足す。
  auto walk = [&](std::vector<int>& cur, int level) {
    static const int dy[4] = {-1, 1, 0, 0}, dx[4] = {0, 0, -1, 1};
    for (std::size_t head = 0; head < cur.size(); ++head) {
      const int v = cur[head], y = v / w, x = v % w;
      for (int d = 0; d < 4; ++d) {
        const int ny = y + dy[d], nx = x + dx[d];
        if (ny < 0 || ny >= h || nx < 0 || nx >= w) continue;
        const int u = ny * w + nx;
        if (g[ny][nx] == '.' && dist[u] == -1) dist[u] = level, cur.push_back(u);
      }
    }
  };
  std::vector<int> cur = {sw};
  dist[sw] = 0;
  walk(cur, 0);
  for (int level = 1; !cur.empty() && dist[tw] == -1; ++level) {
    std::vector<int> next;
    for (const int v : cur) {
      const int y = v / w, x = v % w;
      for (int dy = -2; dy <= 2; ++dy)
        for (int dx = -2; dx <= 2; ++dx) {
          const int ny = y + dy, nx = x + dx;
          if (ny < 0 || ny >= h || nx < 0 || nx >= w) continue;
          const int u = ny * w + nx;
          if (g[ny][nx] == '.' && dist[u] == -1) dist[u] = level, next.push_back(u);
        }
    }
    walk(next, level);
    cur.swap(next);
  }
  printf("%d\n", dist[tw]);
}
