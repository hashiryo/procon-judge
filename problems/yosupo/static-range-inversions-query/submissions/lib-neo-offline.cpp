// https://judge.yosupo.jp/problem/static_range_inversions_query
// NeoLibrary の range_inversions (neo/algo/count/sequence/range_inversions.hpp)。クエリを全部読み、右端の順に答える。
#include <utility>
#include <vector>
#include "neo/algo/count/sequence/range_inversions.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;

signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int n, q;
 in >> n >> q;
 vector<int> a(n);
 vector<pair<int, int>> qs(q);
 in >> a >> qs;
 out.print_lines(range_inversions(a, qs));
}
