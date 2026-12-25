// NeoLibrary の OrderedSet<true> (neo/base/ds/set/OrderedSet.hpp、B+ 木) を使う。順序つきの多重集合の部品は
// 無いので、追加される値をクエリより先に全部読んで座標圧縮し、値の順位そのものをキーにする。
// k は 5 以下なので、同じ値の重複は 5 個までに切り詰めて入れる。5 個を超える値があれば、その値だけで
// 5 個の要素があり、k 番目の答えはその値で決まるので、切り詰めても答えは変わらない。
// キーは 値の順位 * 5 + 重複の順番 (0 から 4)。入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/set/OrderedSet.hpp"

int main() {
  Scanner in;
  Printer out;
  int q;
  in >> q;
  struct Query {
    int type;
    long long x;
    int k;
  };
  std::vector<Query> qs(q);
  std::vector<long long> vals;
  vals.reserve(q);
  for (auto& qu : qs) {
    in >> qu.type >> qu.x;
    qu.k = 0;
    if (qu.type == 1)
      vals.push_back(qu.x);
    else
      in >> qu.k;
  }
  std::sort(vals.begin(), vals.end());
  vals.erase(std::unique(vals.begin(), vals.end()), vals.end());
  OrderedSet<true> os;
  std::vector<int> copies(vals.size(), 0);
  for (const auto& qu : qs) {
    if (qu.type == 1) {
      const int idx = int(std::lower_bound(vals.begin(), vals.end(), qu.x) - vals.begin());
      if (copies[idx] < 5) {
        os.insert(idx * 5 + copies[idx]);
        ++copies[idx];
      }
    } else if (qu.type == 2) {
      // qu.x 以下の要素の個数。値の順位が pos 未満のキーはすべて pos * 5 未満。
      const int pos = int(std::upper_bound(vals.begin(), vals.end(), qu.x) - vals.begin());
      const int count = os.count_le(pos * 5 - 1);
      if (count < qu.k)
        out << -1 << '\n';
      else
        out << vals[*os.kth(count - qu.k) / 5] << '\n';
    } else {
      // qu.x 未満の要素の個数。値の順位が pos 未満のキーはすべて pos * 5 未満。
      const int pos = int(std::lower_bound(vals.begin(), vals.end(), qu.x) - vals.begin());
      const int less = os.count_lt(pos * 5);
      if (os.size() - less < qu.k)
        out << -1 << '\n';
      else
        out << vals[*os.kth(less + qu.k - 1) / 5] << '\n';
    }
  }
}
