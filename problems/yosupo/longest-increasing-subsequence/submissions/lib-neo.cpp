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
 const auto [_, cand]= longest_increasing_subsequence(A);
 vector<int> ids;
 for(const auto& c: cand) ids.push_back(c.front());
 out.print(ids.size());
 out.print(ids);
 return 0;
}
