// Library Checker の big_integer/multiplication_of_big_integers
// (yosupo06/library-checker-problems、testdata.toml の pin 5994acc) の素朴解。
// sol には correct.cpp しか無いので、10 進の筆算 (O(桁数^2)) を書いた。
// 小さいケースは通るが、大きいケースは 10 秒を超える (TLE)。
#include "pj.hpp"

namespace {

// 符号なし・先頭 0 なしの 10 進文字列どうしの積。
string mul_abs(const string& a, const string& b) {
  if (a == "0" || b == "0") return "0";
  int n = (int)a.size(), m = (int)b.size();
  vector<int> r(n + m, 0);  // 下の桁から
  for (int i = n - 1; i >= 0; --i) {
    int da = a[i] - '0';
    if (da == 0) continue;
    int carry = 0, k = n - 1 - i;
    for (int j = m - 1; j >= 0; --j) {
      int cur = r[k] + da * (b[j] - '0') + carry;
      r[k++] = cur % 10;
      carry = cur / 10;
    }
    while (carry) {
      int cur = r[k] + carry;
      r[k++] = cur % 10;
      carry = cur / 10;
    }
  }
  int len = n + m;
  while (len > 1 && r[len - 1] == 0) --len;
  string c;
  c.reserve(len);
  for (int i = len - 1; i >= 0; --i) c.push_back(char('0' + r[i]));
  return c;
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
    string c = mul_abs(a, b);
    if (na != nb && c != "0") c.insert(c.begin(), '-');
    out += c;
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
}
