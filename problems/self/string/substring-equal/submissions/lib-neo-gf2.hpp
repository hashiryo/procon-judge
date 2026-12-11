#pragma once
// 体 GF(2^64) のローリングハッシュ (problems/_shared/hashlazy/RollingHashGf2.hpp) を呼ぶ提出。
// 写し元の lib-neo.hpp から include と型の名前だけを替えたもの。1 文字ずつ表を作る版を使う。
#include "pj.hpp"
#include "_shared/hashlazy/RollingHashGf2.hpp"

struct Solver {
  RollingHashGf2 rh;
  explicit Solver(const string &s) : rh(s) {}
  bool equal(int a, int b, int len) { return rh.equal(a, b, len); }
};
