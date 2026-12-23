// NeoLibrary の tree_distance_frequency (neo/algo/count/graph/tree_distance_frequency.hpp) で、木の距離の頻度表を出す。
#include <utility>
#include <vector>
#include "neo/algo/count/graph/tree_distance_frequency.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;

signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<pair<int, int>> es(N - 1);
 in >> es;
 const auto ans= tree_distance_frequency(N, es);
 out.print(span(ans).subspan(1));
}
