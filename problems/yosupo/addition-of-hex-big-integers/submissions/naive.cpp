// Library Checker の big_integer/addition_of_hex_big_integers
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc) の素朴解。
// sol には correct.cpp しか無いので、16 進の桁ごとに足す形を書いた。
// 時間は文字数に比例するだけなので、この問題の制約では大きいケースも TLE しない。
#include <algorithm>

#include "pj.hpp"

namespace {

int hex_value(char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }

char hex_digit(int d) { return d < 10 ? char('0' + d) : char('A' + d - 10); }

// 符号なし・先頭 0 なしの 16 進文字列どうしの和。
string add_abs(const string& a, const string& b) {
  string r;
  r.reserve(max(a.size(), b.size()) + 1);
  int i = (int)a.size() - 1, j = (int)b.size() - 1, carry = 0;
  while (i >= 0 || j >= 0 || carry) {
    int d = carry;
    if (i >= 0) d += hex_value(a[i--]);
    if (j >= 0) d += hex_value(b[j--]);
    r.push_back(hex_digit(d & 15));
    carry = d >> 4;
  }
  reverse(r.begin(), r.end());
  return r;
}

// |a| >= |b| のとき、符号なし・先頭 0 なしの 16 進文字列の差。
string sub_abs(const string& a, const string& b) {
  string r;
  r.reserve(a.size());
  int i = (int)a.size() - 1, j = (int)b.size() - 1, borrow = 0;
  while (i >= 0) {
    int d = hex_value(a[i--]) - borrow;
    if (j >= 0) d -= hex_value(b[j--]);
    if (d < 0) {
      d += 16;
      borrow = 1;
    } else {
      borrow = 0;
    }
    r.push_back(hex_digit(d));
  }
  while (r.size() > 1 && r.back() == '0') r.pop_back();
  reverse(r.begin(), r.end());
  return r;
}

}  // namespace

int main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  string out;
  while (t--) {
    string a = read_token(), b = read_token();
    bool na = a[0] == '-', nb = b[0] == '-';
    if (na) a.erase(a.begin());
    if (nb) b.erase(b.begin());
    string c;
    if (na == nb) {
      c = add_abs(a, b);
      if (na && c != "0") c.insert(c.begin(), '-');
    } else {
      // 絶対値の大きい側から小さい側を引き、大きい側の符号を付ける。
      bool a_big = a.size() != b.size() ? a.size() > b.size() : a >= b;
      if (a_big) {
        c = sub_abs(a, b);
        if (na && c != "0") c.insert(c.begin(), '-');
      } else {
        c = sub_abs(b, a);
        if (nb && c != "0") c.insert(c.begin(), '-');
      }
    }
    out += c;
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
