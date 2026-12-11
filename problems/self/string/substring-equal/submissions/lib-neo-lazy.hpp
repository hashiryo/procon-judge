#pragma once
// 法 2^61 - 1 の剰余を遅らせたローリングハッシュ (problems/_shared/hashlazy/RollingHashLazy.hpp) を呼ぶ提出。
// 写し元の lib-neo.hpp から include と型の名前だけを替えたもの。1 文字ずつ表を作る版を使う。
#include "pj.hpp"
#include "_shared/hashlazy/RollingHashLazy.hpp"

struct Solver {
  RollingHashLazy rh;
  explicit Solver(const string &s) : rh(s) {}
  bool equal(int a, int b, int len) { return rh.equal(a, b, len); }
};
