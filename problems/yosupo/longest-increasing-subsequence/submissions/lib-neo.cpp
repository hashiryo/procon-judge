#include <vector>
#include "neo/algo/optimize/sequence/longest_increasing_subsequence.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<int> A(N);
 in >> A;
 const auto ids= longest_increasing_subsequence_indices(A);
 out.print(ids.size());
 out.print(ids);
 return 0;
}
