// NeoLibrary の接尾辞配列と LCP 配列。接尾辞配列の順で前と後ろの接尾辞との LCP の和を、単調なスタックで両側から求める (lib-sa.cpp と同じ解き方)。
#include <string>
#include <utility>
#include <vector>
#include "neo/base/ds/string/suffix_array.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 string S;
 in >> N >> S;
 const vector<int> sa= suffix_array(S), lcp= lcp_array(S, sa);
 vector<long long> ans(N);
 for(int i= 0; i < N; ++i) ans[sa[i]]= N - sa[i];
 vector<pair<int, int>> st;  // (LCP の最小, それが続く数)
 st.reserve(N);
 // 次の接尾辞との LCP が h のとき、それまでの接尾辞全部との LCP の和を返す。
 auto sweep= [&](long long sum, int h) {
  int cnt= 1;
  while(!st.empty() && st.back().first >= h) sum-= (long long)st.back().first * st.back().second, cnt+= st.back().second, st.pop_back();
  st.emplace_back(h, cnt);
  return sum + (long long)h * cnt;
 };
 long long s= 0;
 for(int i= 1; i < N; ++i) s= sweep(s, lcp[i - 1]), ans[sa[i]]+= s;
 st.clear(), s= 0;
 for(int i= N; --i;) s= sweep(s, lcp[i - 1]), ans[sa[i - 1]]+= s;
 for(long long x: ans) out << x << '\n';
 return 0;
}
