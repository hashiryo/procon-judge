#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけを使い、Z 配列を素直に求める提出。
// z[i] = lcp(s, s[i..))。区間を受ける lcp は署名を切り出さないので、特化したアルゴリズムを使わない書き比べになる。
// lib-neo-pstr.hpp と同じ書き方で、型だけを SignatureString に替えてある。
#include <string>
#include <vector>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  SignatureString s;
  vector<int> z;
  explicit Solver(const string &str): s(str) {}
  void run() {
    const int n= s.size();
    z.assign(n, 0);
    if(n) z[0]= n;
    for(int i= 1; i < n; ++i) z[i]= s.lcp(0, i);
  }
  const vector<int> &answer() const { return z; }
};
