// 期待出力を作る参照実装。頂点ごとに、子の部分木の大きさの部分和のうち、合計の半分にいちばん近いものを取る。
// 同じ大きさは 2 個を残して倍の大きさ 1 個にまとめ (種類は合計の平方根くらいになる)、bitset をずらして足す。
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <vector>
using namespace std;
static long long half(const vector<int>& a, long long total) {
  map<long long, long long> count;
  for (int x : a) ++count[x];
  vector<uint64_t> b(total / 64 + 1);
  b[0] = 1;
  for (auto it = count.begin(); it != count.end(); ++it) {
    const long long v = it->first, more = (it->second - 1) / 2;
    if (more) count[2 * v] += more;
    for (long long c = it->second - 2 * more; c--;) {
      const size_t q = v / 64, s = v % 64;
      for (size_t k = b.size(); k-- > q;) {
        uint64_t t = b[k - q] << s;
        if (s && k > q) t |= b[k - q - 1] >> (64 - s);
        b[k] |= t;
      }
    }
  }
  long long x = total / 2;
  while (!(b[x / 64] >> (x % 64) & 1)) --x;
  return x;
}
int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<int> parent(n + 1), size(n + 1, 1);
  vector<vector<int>> child(n + 1);
  for (int i = 2; i <= n; ++i)
    if (scanf("%d", &parent[i]) != 1) return 1;
  for (int i = n; i > 1; --i) size[parent[i]] += size[i], child[parent[i]].push_back(size[i]);
  long long answer = 0;
  for (int v = 1; v <= n; ++v) {
    if (child[v].empty()) continue;
    const long long total = size[v] - 1, big = *max_element(child[v].begin(), child[v].end());
    const long long x = 2 * big >= total ? big : half(child[v], total);
    answer += x * (total - x);
  }
  printf("%lld\n", answer);
}
