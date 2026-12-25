// abc343-g の愚直解。重複と、ほかの文字列に含まれる文字列を落としてから、残った文字列の順列を
// 全部試し、その順に最大の重なりでつないだ文字列の長さの最小を求める。ビット DP を使わないので、
// 提出とは別の考え方になる。O(K! K S) なので、小さい入力 (N は 6 以下) でだけ使う。
#include <algorithm>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

static int overlap(const std::string& a, const std::string& b) {
  const int limit = int(std::min(a.size(), b.size()));
  for (int len = limit; len >= 1; --len) {
    bool ok = true;
    for (int i = 0; i < len; ++i)
      if (a[a.size() - len + i] != b[i]) {
        ok = false;
        break;
      }
    if (ok) return len;
  }
  return 0;
}

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n;
  if (!(std::cin >> n)) return 1;
  std::vector<std::string> input(n);
  for (auto& s : input) std::cin >> s;
  std::vector<std::string> uniq;
  for (const auto& s : input)
    if (std::find(uniq.begin(), uniq.end(), s) == uniq.end()) uniq.push_back(s);
  std::vector<std::string> kept;
  for (const auto& s : uniq) {
    bool contained = false;
    for (const auto& t : uniq)
      if (t != s && t.find(s) != std::string::npos) {
        contained = true;
        break;
      }
    if (!contained) kept.push_back(s);
  }
  const int k = int(kept.size());
  if (k == 0) {
    puts("0");
    return 0;
  }
  std::vector<int> perm(k);
  std::iota(perm.begin(), perm.end(), 0);
  int best = 0;
  for (const auto& s : kept) best += int(s.size());
  do {
    int len = int(kept[perm[0]].size());
    for (int i = 1; i < k; ++i) len += int(kept[perm[i]].size()) - overlap(kept[perm[i - 1]], kept[perm[i]]);
    best = std::min(best, len);
  } while (std::next_permutation(perm.begin(), perm.end()));
  printf("%d\n", best);
}
