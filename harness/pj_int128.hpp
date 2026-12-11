#pragma once
#include "pj.hpp"
// 128 bit の整数の十進の読み書き。pj.hpp の FastScanner と print_all は 64 bit までしか扱えないので、
// 128 bit が要る問題の base.cpp だけがこのヘッダを読む (pj.hpp を変えると全問題が測り直しになるため)。
//
// 読みは stdin から空白で区切られた 1 個を読む。getchar を使うので scanf や read_token と混ぜてよい。
// 書くほうは pj.hpp の put_u64、put_int と同じ形で、char の並びに桁を書いて次の位置を返す。
using u128 = unsigned __int128;
using i128 = __int128;

// v を十進で p に書く。p は 40 byte 以上あけること (u128 の最大で 39 文字)。
inline char *put_u128(char *p, unsigned __int128 v) {
  if (v == 0) {
    *p++ = '0';
    return p;
  }
  char tmp[40];
  int len = 0;
  while (v) tmp[len++] = char('0' + (int)(v % 10)), v /= 10;
  while (len) *p++ = tmp[--len];
  return p;
}

// x を十進で p に書く。p は 41 byte 以上あけること (符号と i128 の最小値で 40 文字)。
inline char *put_i128(char *p, __int128 x) {
  if (x < 0) {
    *p++ = '-';
    return put_u128(p, (unsigned __int128)0 - (unsigned __int128)x);
  }
  return put_u128(p, (unsigned __int128)x);
}

namespace pj_int128_internal {
// 空白を飛ばして次の 1 文字を返す。警告を避けるため int で返す (EOF は -1)。
inline int next_nonspace() {
  int c = getchar();
  while (c != EOF && isspace(c)) c = getchar();
  return c;
}
[[noreturn]] inline void bad_input() {
  fprintf(stderr, "input format error\n");
  exit(1);
}
// 十進の桁を読む。最初の 1 文字 c は数字であること。
inline unsigned __int128 read_digits(int c) {
  unsigned __int128 v = 0;
  while (c >= '0' && c <= '9') v = v * 10 + (unsigned)(c - '0'), c = getchar();
  return v;
}
}  // namespace pj_int128_internal

// 空白で区切られた次のトークンを符号なしの 128 bit として読む。読めなければ input format error で落とす。
inline unsigned __int128 read_u128() {
  const int c = pj_int128_internal::next_nonspace();
  if (c < '0' || c > '9') pj_int128_internal::bad_input();
  return pj_int128_internal::read_digits(c);
}

// 空白で区切られた次のトークンを符号付きの 128 bit として読む。'-' を受ける。
inline __int128 read_i128() {
  int c = pj_int128_internal::next_nonspace();
  const bool neg = c == '-';
  if (neg) c = getchar();
  if (c < '0' || c > '9') pj_int128_internal::bad_input();
  const unsigned __int128 v = pj_int128_internal::read_digits(c);
  // i128 の最小値 (-2^127) も、符号を付ける前に 0 - v で作ればあふれない。
  return neg ? (__int128)((unsigned __int128)0 - v) : (__int128)v;
}
