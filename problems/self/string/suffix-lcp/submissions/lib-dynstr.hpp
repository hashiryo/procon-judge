#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけを使い、2 つの接尾辞の LCP を範囲を受ける lcp で書く提出。
// 接尾辞配列や区間最小を自分で持たない書き比べになる。lib-neo-pstr.hpp と同じ書き方で、型だけを SignatureString に替えてある。
#include <string>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  SignatureString s;
  explicit Solver(const string &str): s(str) {}
  int lcp(int i, int j) { return s.lcp(i, j); }
};
