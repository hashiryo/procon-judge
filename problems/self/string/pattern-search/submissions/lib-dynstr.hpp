#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけを使い、位置ごとの lcp でパターンの出現位置を求める提出。
// 特化したアルゴリズム (KMP、Z) を使わない書き比べになる。lib-neo-pstr.hpp と同じ書き方で、型だけを SignatureString に替えてある (テキストは構築のとき、パターンは run の中で組む)。
#include <string>
#include <vector>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  const string &t, &p;
  SignatureString tp;
  vector<int> pos;
  Solver(const string &tt, const string &pp): t(tt), p(pp), tp(tt) {}
  void run() {
    const int n= (int)t.size(), m= (int)p.size();
    const SignatureString pp(p);
    for(int i= 0; i + m <= n; ++i)
      if(tp.lcp(i, pp, 0) == m) pos.push_back(i);
  }
  const vector<int> &answer() const { return pos; }
};
