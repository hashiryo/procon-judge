// NeoLibrary の Rational (neo/base/core/algebra/Rational.hpp) で循環小数を分数に直す。
// 今の Library の lib.cpp (mylib/algebra/Rational.hpp) と同じ算法。
#include <iostream>
#include <string>
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Q= Rational<long long>;
 string str;
 in >> str;
 if(str.back() != ')') str+= "(0)";
 long long pw[12]= {1};
 for(int i= 0; i < 11; ++i) pw[i + 1]= pw[i] * 10;
 int p= str.find('.'), q= str.find('(');
 string a= str.substr(0, p);
 string b= str.substr(p + 1, q - p - 1);
 string c= str.substr(q + 1, str.size() - q - 2);
 int n= b.length();
 Q ans= stoi(a);
 if(n) ans+= Q(stoi(b), pw[n]);
 ans+= Q(stoi(c), pw[n] * (pw[c.length()] - 1));
 out << ans.num << "/" << ans.den << '\n';
 return 0;
}
