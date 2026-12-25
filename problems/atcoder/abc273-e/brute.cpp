// abc273-e の愚直解。列 A を std::vector で持ち、SAVE は列をそのまま写し、LOAD は写した列を戻す。
// 版を共有する永続スタックは使わないので、参照実装とは別の書き方になる。O(Q^2) なので、小さい入力でだけ使う。
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>

int main() {
  int q;
  if (scanf("%d", &q) != 1) return 1;
  std::vector<int> a;
  std::unordered_map<int, std::vector<int>> book;
  for (int i = 0; i < q; ++i) {
    char op[16];
    if (scanf("%15s", op) != 1) return 1;
    if (strcmp(op, "ADD") == 0) {
      int x;
      if (scanf("%d", &x) != 1) return 1;
      a.push_back(x);
    } else if (strcmp(op, "DELETE") == 0) {
      if (!a.empty()) a.pop_back();
    } else if (strcmp(op, "SAVE") == 0) {
      int y;
      if (scanf("%d", &y) != 1) return 1;
      book[y] = a;
    } else {
      int z;
      if (scanf("%d", &z) != 1) return 1;
      const auto it = book.find(z);
      if (it == book.end()) a.clear();
      else a = it->second;
    }
    printf("%d%c", a.empty() ? -1 : a.back(), i + 1 == q ? '\n' : ' ');
  }
}
