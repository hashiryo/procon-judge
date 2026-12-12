#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけを使い、部分文字列の一致判定を範囲の compare で書く提出。
// ローリングハッシュを自分で持たない書き比べになる。lib-neo-pstr.hpp と同じ書き方で、型だけを SignatureString に替えてある。
#include <string>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  SignatureString s;
  explicit Solver(const string &str): s(str) {}
  bool equal(int a, int b, int len) { return s.compare(a, len, s, b, len) == 0; }
};
