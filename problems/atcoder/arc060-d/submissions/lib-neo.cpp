// https://atcoder.jp/contests/arc060/tasks/arc060_d
// 接頭辞の最短周期を接頭辞関数で求め、分割の位置ごとに両側が周期列でないかを数える。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/prefix_function.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string w;
 in >> w;
 int n= w.length();
 auto pf= prefix_function(w);
 vector<int> p(n + 1);
 p[0]= -1;
 for(int i= 1; i <= n; ++i) p[i]= pf[i - 1];
 for(int i= 0; i <= n; ++i) p[i]= i - p[i];
 if(n % p[n] != 0 || n == p[n]) return out << 1 << '\n' << 1 << '\n', 0;
 if(p[n] == 1) return out << n << '\n' << 1 << '\n', 0;
 out << 2 << '\n';
 reverse(w.begin(), w.end());
 auto qf= prefix_function(w);
 vector<int> q(n + 1);
 q[0]= -1;
 for(int i= 1; i <= n; ++i) q[i]= qf[i - 1];
 for(int i= 0; i <= n; ++i) q[i]= i - q[i];
 int ans= 0;
 for(int i= 1; i < n; ++i) ans+= (i % p[i] != 0 || i == p[i]) && ((n - i) % q[n - i] != 0 || (n - i) == q[n - i]);
 out << ans << '\n';
 return 0;
}
