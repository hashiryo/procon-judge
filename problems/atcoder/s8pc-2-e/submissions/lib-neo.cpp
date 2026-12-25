// https://atcoder.jp/contests/s8pc-2/tasks/s8pc_2_e
// すべての部分文字列の長さの和から、接尾辞配列の隣り合う接尾辞の共通接頭辞ぶんの重複を引く。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/suffix_array.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string S;
 in >> S;
 int N= S.length();
 vector<int> sa= suffix_array(S);
 vector<int> lcp= lcp_array(S, sa);
 long long ans= (long long)N * (N + 1) / 2 * (N + 2) / 3;
 for(int i= 0; i < N - 1; i++) ans-= (long long)lcp[i] * (lcp[i] + 1) / 2;
 out << ans << '\n';
 return 0;
}
