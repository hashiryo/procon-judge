// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の OrderedSet<true> (neo/base/ds/set/OrderedSet.hpp、B+ 木) を使う。順序つきの多重集合の部品は
// 無いので、追加される値をクエリより先に全部読んで座標圧縮し、値の順位そのものをキーにする。
// k は 5 以下なので、同じ値の重複は 5 個までに切り詰めて入れる。5 個を超える値があれば、その値だけで
// 5 個の要素があり、k 番目の答えはその値で決まるので、切り詰めても答えは変わらない。
// キーは 値の順位 * 5 + 重複の順番 (0 から 4)。入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <cstdint>
#include <vector>
// 出力を速く書く道具。64 KiB の領域に溜めて、いっぱいになったら fwrite で流す。
// out << x、out.print(a, b, c) (空白で区切って最後に改行)、out.print_lines(v) (要素を 1 行に 1 つずつ)、out.flush() を使う。
// 破棄のときに flush するが、exit() で終えると破棄が走らず、溜めた分が残るので、そのときは先に flush() すること。
// 書ける型は、整数 (64 bit までと __int128)、char、const char*、std::string、std::string_view、浮動小数点数、
// void write(std::string&) const を持つ型 (BigInt、GF2p64 など)、out に << で書く void write(Out&) const を持つ型 (幾何の型)、
// 法を持つ整数の型 (ZMod など。write があっても val() を整数として書く)、これらの std::pair と std::tuple (空白で区切る)、
// data() と size() を持つ並び (std::vector、std::array、std::span。要素を空白で区切る)。
// 浮動小数点数は既定で、その型で往復して同じ値に戻る最短の %g で書く (out.shortest())。out.fixed(k) で小数 k 桁の固定の形に変えられる。
// std::to_chars が浮動小数点数を受ける処理系では to_chars で書き、無いときは固定の形を snprintf("%.*f")、最短の形を %g の探索に落とす。
// printf や std::cout と混ぜると順序が入れ替わるので、混ぜないこと。
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <charconv>
#include <memory>
#ifndef NEO_PRINTER_TO_CHARS
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
#define NEO_PRINTER_TO_CHARS 1
#else
#define NEO_PRINTER_TO_CHARS 0
#endif
#endif
class Printer;
namespace printer_internal {
// 2 桁ずつ表から写して、整数を速く書く。
inline constexpr char digits2[] =
    "00010203040506070809101112131415161718192021222324252627282930313233343536373839"
    "40414243444546474849505152535455565758596061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";
// 書き先は 21 byte 以上あけること (64 bit の最小値で 20 文字)。終端の次の位置を返す。
// 桁の数を先に求め、下の桁から 2 桁ずつ書く。
inline char* put_u64(char* p, unsigned long long u) {
 if (u < 10) return *p= char('0' + u), p + 1;
 static constexpr unsigned long long pow10[20]= {1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull, 1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull, 100000000000000ull, 1000000000000000ull, 10000000000000000ull, 100000000000000000ull, 1000000000000000000ull, 10000000000000000000ull};
 const int t= ((64 - __builtin_clzll(u)) * 1233) >> 12;  // log10(2) ≈ 1233 / 4096 なので、桁の数は t か t + 1
 char *const e= p + t + (u >= pow10[t]), *q= e;
 for (; u >= 100; u/= 100) q-= 2, std::memcpy(q, digits2 + 2 * (u % 100), 2);
 if (u >= 10) std::memcpy(q - 2, digits2 + 2 * u, 2);
 else q[-1]= char('0' + u);
 return e;
}
inline char* put_int(char* p, long long x) {
 if (x < 0) {
  *p++= '-';
  return put_u64(p, 0ull - (unsigned long long)x);
 }
 return put_u64(p, (unsigned long long)x);
}
#ifdef __SIZEOF_INT128__
// x (10^8 未満) を、先頭の 0 も書く 8 桁にして p に書く。
inline void put8(char* p, unsigned x) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 unsigned long long v= x / 10000 | (unsigned long long)(x % 10000) << 32;  // 4 桁ずつ (上の桁を下の byte に)
 const unsigned long long h= (v * 10486 >> 20) & 0x0000007f0000007full;   // 各 32 bit を 100 で割る
 v= h | (v - h * 100) << 16;
 const unsigned long long t= (v * 103 >> 10) & 0x000f000f000f000full;  // 各 16 bit を 10 で割る
 v= (t | (v - t * 10) << 8) | 0x3030303030303030ull;
 std::memcpy(p, &v, 8);
#else
 for (int i= 6; i >= 0; i-= 2, x/= 100) std::memcpy(p + i, digits2 + 2 * (x % 100), 2);
#endif
}
// 書き先は 39 byte 以上あけること (128 bit の最大値で 39 文字)。10^19 で割った商を先に書き、余りを 19 桁で続ける。
// 128 bit の割り算の呼び出し (__udivti3) を避け、10^19 の逆数を掛けて商を求める (Möller と Granlund の 2 語を 1 語で割る方法)。
inline char* put_u128(char* p, unsigned __int128 u) {
 if (!(u >> 64)) return put_u64(p, (unsigned long long)u);
 constexpr unsigned long long E19= 10000000000000000000ull;  // 2^63 より大きいので、そのまま正規化されている
 constexpr unsigned long long INV= (unsigned long long)(~(unsigned __int128)0 / E19 - ((unsigned __int128)1 << 64));
 unsigned long long h= (unsigned long long)(u >> 64);
 const unsigned long long lo= (unsigned long long)u, qh= h >= E19;
 if (qh) h-= E19;
 const unsigned __int128 m= (unsigned __int128)INV * h + ((unsigned __int128)h << 64 | lo);
 unsigned long long q= (unsigned long long)(m >> 64) + 1, r= lo - q * E19;
 if (r > (unsigned long long)m) --q, r+= E19;
 if (r >= E19) ++q, r-= E19;
 p= put_u128(p, (unsigned __int128)qh << 64 | q);
 const unsigned long long top= r / 10000000000000000ull, rest= r % 10000000000000000ull;  // 3 桁と 16 桁
 p[0]= char('0' + top / 100), std::memcpy(p + 1, digits2 + 2 * (top % 100), 2);
 put8(p + 3, unsigned(rest / 100000000)), put8(p + 11, unsigned(rest % 100000000));
 return p + 19;
}
#endif
// その型で往復して同じ値に戻る最短の形 (%g の最短) で書く。書いた長さを返す。
// std::to_chars が浮動小数点数を受ける処理系では to_chars の shortest を使う。
inline int format_shortest(char* buf, float x) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + 32, x); ec == std::errc()) return int(p - buf);
#endif
 for (int p= 1; p <= 9; ++p) {
  const int n= std::snprintf(buf, 32, "%.*g", p, double(x));
  if (std::strtof(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.9g", double(x));
}
inline int format_shortest(char* buf, double x) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + 32, x); ec == std::errc()) return int(p - buf);
#endif
 for (int p= 1; p <= 17; ++p) {
  const int n= std::snprintf(buf, 32, "%.*g", p, x);
  if (std::strtod(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.17g", x);
}
inline int format_shortest(char* buf, long double x) {
 // to_chars の long double は処理系によって無いので、いつも %Lg を探す。
 for (int p= 1; p <= 21; ++p) {
  const int n= std::snprintf(buf, 32, "%.*Lg", p, x);
  if (std::strtold(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.21Lg", x);
}
// 小数 k 桁の固定の形で書く。書いた長さを返し、収まらなければ snprintf の要る長さ (cap 以上) を返す。
inline int format_fixed(char* buf, std::size_t cap, float x, int k) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + cap, x, std::chars_format::fixed, k); ec == std::errc()) return int(p - buf);
#endif
 return std::snprintf(buf, cap, "%.*f", k, double(x));
}
inline int format_fixed(char* buf, std::size_t cap, double x, int k) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + cap, x, std::chars_format::fixed, k); ec == std::errc()) return int(p - buf);
#endif
 return std::snprintf(buf, cap, "%.*f", k, x);
}
inline int format_fixed(char* buf, std::size_t cap, long double x, int k) {
 // to_chars の long double は処理系によって無いので、いつも %Lf に落とす。
 return std::snprintf(buf, cap, "%.*Lf", k, x);
}
// void write(std::string&) const を持つ型 (1 トークンの形を書く型)。
template <class T> constexpr bool has_token_write_v= requires(const T& x, std::string& s) { x.write(s); };
// out に << で書く void write(Out&) const を持つ型 (幾何の型)。Out は Printer か ostream。
template <class T, class Out> constexpr bool has_out_write_v= requires(const T& x, Out& out) { x.write(out); };
// 法を持つ整数の型 (ZMod など)。static mod() と、整数を返す val() を持つ。
template <class T> constexpr bool is_modular_v= requires(const T& x) { T::mod(); requires std::is_integral_v<decltype(x.val())>; };
// data() と size() を持つ並び (std::vector、std::array、std::span など)。文字列と、自分の write を持つ型は除く。
template <class T> constexpr bool is_sequence_v= !std::is_same_v<T, std::string> && !std::is_same_v<T, std::string_view> && !has_token_write_v<T> && !has_out_write_v<T, Printer> && requires(const T& x) { *x.data(); x.size(); };
template <class T> constexpr bool always_false_v= false;
#ifdef __SIZEOF_INT128__
template <class T> constexpr bool is_signed_int_v= std::is_signed_v<T> || std::is_same_v<T, __int128>;
template <class T> constexpr bool is_int128_v= std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;
#else
template <class T> constexpr bool is_signed_int_v= std::is_signed_v<T>;
template <class T> constexpr bool is_int128_v= false;
#endif
}
// 出力を書く道具。1 つの翻訳単位に 1 つ作り、out << x と out.print(...) で書く。
class Printer {
 public:
  Printer(): buf_(new char[CAP]) {}
  ~Printer() { flush(); }
  Printer(const Printer&)= delete;
  Printer& operator=(const Printer&)= delete;
  template <class T> Printer& operator<<(const T& x) {
   put(x);
   return *this;
  }
  // 文字列の定数と const char* は呼ぶ側に展開させる。定数は長さがコンパイル時に決まり、strlen の呼び出しが消える。
  [[gnu::always_inline]] Printer& operator<<(const char* s) {
   append(s, std::strlen(s));
   return *this;
  }
  // 空白で区切って並べ、最後に改行する。
  template <class T, class... Rest> void print(const T& a, const Rest&... rest) {
   put(a);
   ((put(' '), put(rest)), ...);
   put('\n');
  }
  // 並びの要素を、1 行に 1 つずつ書く。
  template <class T> void print_lines(const T& v) { put_each(v.data(), v.size(), '\n'); }
  // 溜めた分を fwrite して fflush する。対話の問題では、読む前に呼ぶ。
  void flush() {
   drain();
   std::fflush(stdout);
  }
  // 以後の浮動小数点数を、小数 k 桁の固定の形で書く (k が負なら 0 にする)。
  Printer& fixed(int k) {
   fixed_digits_= k > 0 ? k : 0;
   return *this;
  }
  // 以後の浮動小数点数を、読み直すと同じ値に戻る最短の形で書く (既定)。
  Printer& shortest() {
   fixed_digits_= -1;
   return *this;
  }
 protected:  // PrinterSimd が、溜める領域と 1 個ずつの書き方を使う
  static constexpr std::size_t CAP= std::size_t(1) << 16;
  std::unique_ptr<char[]> buf_;
  std::size_t len_= 0;
  std::string tmp_;        // write(std::string&) を持つ型は、ここに書いてから写す
  int fixed_digits_= -1;  // -1 なら最短の形、0 以上なら小数の桁数
  void drain() {
   if (len_) std::fwrite(buf_.get(), 1, len_, stdout), len_= 0;
  }
  // 続けて n 文字 (CAP 以下) を書ける所を返す。
  char* room(std::size_t n) {
   if (len_ + n > CAP) drain();
   return buf_.get() + len_;
  }
  void append(const char* s, std::size_t n) {
   if (n > CAP / 2) return drain(), void(std::fwrite(s, 1, n, stdout));
   std::memcpy(room(n), s, n), len_+= n;
  }
  template <class T> void put(const T& x) {
   using U= std::remove_cvref_t<T>;
   if constexpr (std::is_same_v<U, char>) {
    *room(1)= x, ++len_;
   } else if constexpr (std::is_same_v<U, char*> || std::is_same_v<U, const char*> || (std::is_array_v<U> && std::is_same_v<std::remove_cv_t<std::remove_extent_t<U>>, char>)) {
    append(x, std::strlen(x));
   } else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
    append(x.data(), x.size());
   } else if constexpr (std::is_same_v<U, bool>) {
    put(x ? '1' : '0');
   } else if constexpr (printer_internal::is_int128_v<U> || std::is_integral_v<U>) {
    put_integer(x);
   } else if constexpr (std::is_floating_point_v<U>) {
    put_floating(x);
   } else if constexpr (printer_internal::is_modular_v<U>) {
    put_integer(x.val());
   } else if constexpr (printer_internal::has_token_write_v<U>) {
    tmp_.clear(), x.write(tmp_), append(tmp_.data(), tmp_.size());
   } else if constexpr (printer_internal::has_out_write_v<U, Printer>) {
    x.write(*this);
   } else if constexpr (printer_internal::is_sequence_v<U>) {
    put_each(x.data(), x.size(), ' '), len_-= x.size() > 0;  // 最後の空白は、いつも領域に残っている
   } else if constexpr (requires { std::tuple_size<U>::value; }) {
    std::apply([this](const auto&... e) { ((this->put(e), this->put(' ')), ...); }, x), len_-= std::tuple_size<U>::value > 0;
   } else {
    static_assert(printer_internal::always_false_v<U>, "Printer が書けない型");
   }
  }
  // a[0] から a[n - 1] を書き、どれのあとにも sep を書く。
  template <class T> void put_each(const T* a, std::size_t n, char sep) {
   for (std::size_t i= 0; i < n; ++i) put(a[i]), put(sep);
  }
  template <class T> void put_integer(T x) {
   if constexpr (sizeof(T) <= 8) {
    char* const p= room(24);
    if constexpr (printer_internal::is_signed_int_v<T>) len_+= std::size_t(printer_internal::put_int(p, static_cast<long long>(x)) - p);
    else len_+= std::size_t(printer_internal::put_u64(p, static_cast<unsigned long long>(x)) - p);
   }
#ifdef __SIZEOF_INT128__
   else {
    char *const p= room(40), *q= p;
    unsigned __int128 u= (unsigned __int128)x;
    if constexpr (printer_internal::is_signed_int_v<T>)
     if (x < 0) *q++= '-', u= 0 - u;
    len_+= std::size_t(printer_internal::put_u128(q, u) - p);
   }
#endif
  }
  template <class T> void put_floating(T x) {
   char tmp[64];
   if (fixed_digits_ >= 0) {
    const int n= printer_internal::format_fixed(tmp, sizeof tmp, x, fixed_digits_);
    if (n < int(sizeof tmp)) return append(tmp, std::size_t(n));
    // 大きい数に大きい桁数を指定すると 64 byte に収まらない。要る長さを測ってから書く。
    std::string big(std::size_t(n) + 1, '\0');
    printer_internal::format_fixed(big.data(), big.size(), x, fixed_digits_);
    return append(big.data(), std::size_t(n));
   }
   append(tmp, std::size_t(printer_internal::format_shortest(tmp, x)));
  }
};
#undef NEO_PRINTER_TO_CHARS

// 入力を速く読む道具。fd 0 から read(2) で来ている分だけを読み足す。
// 入力を最初に全部読む形ではないので、対話の問題でも、届いた分だけで読める。
// 長いトークンは領域を倍々に広げて受け、その領域を指す std::string_view として型の read に渡す (写さない)。
// 読める型は、符号つきと符号なしの整数 (64 bit までと __int128)、char (空白でない次の 1 文字)、std::string (トークン)、
// 浮動小数点数、static T read(std::string_view) を持つ型 (BigInt、ZMod、GF2p64 など)、
// in から >> で読む static T read(In&) を持つ型 (幾何の型)、法を持つ整数の型 (static mod() と val() を持つ型。ZMod など)、
// これらを並べた std::pair、std::tuple、std::array (前から順に読む) と、大きさを決めた std::vector と std::span。
// 型の側の read を先に見て、無いときだけ整数の決まりに落ちる。
// 法を持つ整数の型は、18 桁までのトークンなら整数で読んでから剰余にし、それより長ければ read があれば read で、無ければ桁ごとに法で畳んで読む (値は同じ)。
// 入力の終わりを過ぎて読もうとしたときと、整数か浮動小数点数のトークンが読めないときは、stderr に 1 行出して exit(1) する。
// 入力の終わりまで読む問題は while (!in.eof()) で回す。in >> n && n のような std::cin と同じ書き方もできる (真偽は常に真)。
// scanf や std::cin と混ぜてはいけない (Scanner は fd 0 から直接読むので、stdio のバッファと食い違う)。同じ fd に 2 つ以上の Scanner を作ってもいけない。
// read(2) の所だけ #ifdef で切り替える (Windows は _read)。Windows では確かめていない。
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
namespace scanner_internal {
#ifdef __SIZEOF_INT128__
using wide_unsigned= unsigned __int128;
#else
using wide_unsigned= unsigned long long;
#endif
// 空白は空白、\t、\n、\r。
constexpr bool is_white(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
// p から 8 文字がどれも数字なら、その 8 桁の値を w に置いて true を返す。little endian の機械だけで使い、ほかは 1 桁ずつ読む。
inline bool digits8(const char* p, unsigned long long& w) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 unsigned long long x;
 std::memcpy(&x, p, 8);
 x-= 0x3030303030303030ull;  // 数字なら、どのバイトも 0 から 9 になる
 if ((x | (x + 0x7676767676767676ull)) & 0x8080808080808080ull) return false;
 x= x * 10 + (x >> 8);  // 2 桁ずつ (下位の 8 bit に入る)
 x= ((x & 0x000000FF000000FFull) * (100 + (1000000ull << 32)) + ((x >> 16) & 0x000000FF000000FFull) * (1 + (10000ull << 32))) >> 32;
 w= x;
 return true;
#else
 (void)p, (void)w;
 return false;
#endif
}
[[noreturn]] inline void fail(const char* message) {
 std::fprintf(stderr, "Scanner: %s\n", message);
 std::exit(1);
}
// 読めなかったトークンの先頭を添えて落とす。長いトークンでも stderr を埋めないよう、先頭の 32 文字までにする。
[[noreturn]] inline void fail_token(const char* message, std::string_view token) {
 const std::size_t n= token.size() < 32 ? token.size() : 32;
 std::fprintf(stderr, "Scanner: %s (トークンの先頭: %.*s%s)\n", message, int(n), token.data(), n < token.size() ? "..." : "");
 std::exit(1);
}
template <class T> struct is_vector: std::false_type {};
template <class T> struct is_vector<std::vector<T>>: std::true_type {};
template <class T> constexpr bool is_vector_v= is_vector<T>::value;
// std::pair、std::tuple、std::array。
template <class T> constexpr bool is_tuple_v= requires { std::tuple_size<T>::value; };
template <class T> constexpr bool is_array_v= false;
template <class T, std::size_t N> constexpr bool is_array_v<std::array<T, N>> = true;
// 要素を順に読む並び。
template <class T> constexpr bool is_sequence_v= is_vector_v<T> || is_array_v<T>;
template <class T> constexpr bool is_sequence_v<std::span<T>> = true;
// static T read(std::string_view) を持つ型。
template <class T> constexpr bool has_read_v= requires(std::string_view s) { T::read(s); };
// in から >> で読む static T read(In&) を持つ型 (幾何の型)。In は Scanner か istream。
template <class T, class In> constexpr bool has_in_read_v= requires(In& in) { T::read(in); };
// 法を持つ整数の型 (ZMod など)。static mod() と val() を持ち、T(long long) で剰余になる。
template <class T> constexpr bool is_modular_v= requires(const T& x) { T::mod(); x.val(); T(0ll); };
template <class T> constexpr bool always_false_v= false;
#ifdef __SIZEOF_INT128__
template <class T> constexpr bool is_int128_v= std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;
#else
template <class T> constexpr bool is_int128_v= false;
#endif
}
// 入力を読む道具。1 つの翻訳単位に 1 つ作り、in >> x と in.read(...) で読む。
class Scanner {
 public:
  // fd は既定で 0 (標準入力)。buffer_size は最初の領域の大きさで、トークンが収まらなければ倍々に広げる。
  explicit Scanner(int fd= 0, std::size_t buffer_size= std::size_t(1) << 16)
      : fd_(fd), buf_(new char[buffer_size ? buffer_size : 1]), cap_(buffer_size ? buffer_size : 1) {}
  Scanner(const Scanner&)= delete;
  Scanner& operator=(const Scanner&)= delete;
  // in.read() の戻り値。int n = in.read(); のように、そのまま T として受ける。
  // 変換は && 付きなので、auto x = in.read(); と受けた x を使うと組めない (読み漏れを防ぐ)。
  struct Reader {
   Scanner& in;
   template <class T> operator T() && { return in.read_one<T>(); }
  };
  Reader read() { return Reader{*this}; }
  // 左から順に読んで tuple で返す。auto [a, b] = in.read<int, long long>(); は a、b の順に読む。
  template <class T, class... Rest> std::tuple<T, Rest...> read() { return std::tuple<T, Rest...>{read_one<T>(), read_one<Rest>()...}; }
  template <class T> std::vector<T> read_vec(int n) {
   std::vector<T> v(n);
   for (auto& e : v) read_into(e);
   return v;
  }
  // 左から順に読む。std::vector を渡すと、大きさを決めた分だけ要素を順に読む。
  template <class T> Scanner& operator>>(T& x) {
   read_into(x);
   return *this;
  }
  // 並びの一部だけを読む。a[1] から読むなら in >> std::span(a).subspan(1)。
  template <class T> Scanner& operator>>(std::span<T> x) {
   read_into(x);
   return *this;
  }
  // std::cin と同じ書き方 (for (int n; in >> n && n;) など) のための真偽。Scanner は読めないときに exit するので、
  // 真偽を見る時点では常に真になる。入力の終わりで止める読み方には eof() を使う。
  explicit operator bool() const noexcept { return true; }
  // 空白を読み飛ばし、入力が残っていなければ true を返す。ファイルの終わりまで読む問題で while (!in.eof()) と使う。
  bool eof() { return !skip_white(); }
 protected:  // ScannerSimd が、読んだ分の領域と 1 個ずつの読み方を使う
  template <class T> void read_into(T& x) {
   if constexpr (scanner_internal::is_sequence_v<T>) {
    for (auto& e : x) read_into(e);
   } else if constexpr (scanner_internal::is_tuple_v<T>) std::apply([this](auto&... e) { (this->read_into(e), ...); }, x);
   else x= read_one<T>();
  }
  template <class T> T read_one() {
   if constexpr (scanner_internal::is_tuple_v<T>) {
    T x;
    read_into(x);
    return x;
   } else if constexpr (scanner_internal::is_modular_v<T>) return read_modular<T>();
   else if constexpr (scanner_internal::has_read_v<T>) return T::read(next_token());
   else if constexpr (scanner_internal::has_in_read_v<T, Scanner>) return T::read(*this);
   else if constexpr (std::is_same_v<T, char>) return read_char();
   else if constexpr (std::is_same_v<T, std::string>) return std::string(next_token());
   else if constexpr (std::is_same_v<T, bool>) return read_integer<unsigned>() != 0;
   else if constexpr (scanner_internal::is_int128_v<T> || std::is_integral_v<T>) return read_integer<T>();
   else if constexpr (std::is_floating_point_v<T>) return read_floating<T>();
   else static_assert(scanner_internal::always_false_v<T>, "Scanner が読めない型");
  }
  int fd_;
  std::unique_ptr<char[]> buf_;
  std::size_t cap_= 0, pos_= 0, len_= 0;
  bool eof_= false;
  // 領域の後ろに、来ている分だけを読み足す。読めたら true、入力の終わりか読みのエラーなら false。
  bool fill() {
   if (eof_) return false;
   if (len_ == cap_) grow();
   std::ptrdiff_t got;
   do {
#ifdef _WIN32
    got= ::_read(fd_, buf_.get() + len_, unsigned(cap_ - len_));
#else
    got= ::read(fd_, buf_.get() + len_, cap_ - len_);
#endif
   } while (got < 0 && errno == EINTR);
   if (got <= 0) {
    eof_= true;
    return false;
   }
   len_+= std::size_t(got);
   return true;
  }
  void grow() {
   const std::size_t ncap= cap_ ? cap_ * 2 : 1;
   std::unique_ptr<char[]> nb(new char[ncap]);
   if (len_) std::memcpy(nb.get(), buf_.get(), len_);
   buf_= std::move(nb);
   cap_= ncap;
  }
  // 空白を飛ばして次のトークンの先頭に pos_ を合わせる。入力の終わりなら false。
  // 読んだ分を使い切ったら、先頭から読み直す。
  bool skip_white() {
   for (;;) {
    while (pos_ < len_ && scanner_internal::is_white(buf_[pos_])) ++pos_;
    if (pos_ < len_) return true;
    pos_= len_= 0;
    if (!fill()) return false;
   }
  }
  // 次のトークン。領域を指す view を返すので、次の読みの前に使い切ること。
  // トークンが読んだ分の終わりにかかったら、読み終えた前の部分を捨ててトークンを先頭に詰めてから読み足す。
  // 詰めないと、領域がいっぱいのときに前の部分ごと倍に広げるので、領域が入力の長さまで育つ。
  // 詰めたあとも領域がいっぱいなら、トークンが領域より長いので、fill が倍に広げる。
  // 返す view はトークンを読み終えてから作るので、指し先は動かない。
  std::string_view next_token() {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   std::size_t start= pos_;
   for (;;) {
    while (pos_ < len_ && !scanner_internal::is_white(buf_[pos_])) ++pos_;
    if (pos_ < len_) break;
    if (start > 0) {
     std::memmove(buf_.get(), buf_.get() + start, len_ - start);
     pos_-= start, len_-= start, start= 0;
    }
    if (!fill()) break;
   }
   return std::string_view(buf_.get() + start, pos_ - start);
  }
  char read_char() {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   return buf_[pos_++];
  }
  // 次のトークンが読んだ分の中で終わっていれば、符号と 10 進の桁を、切り出さずに直に読む (8 桁ずつまとめて足す)。
  // トークンが読んだ分の終わりにかかるときと、桁が most を超えるときは、何も進めずに false を返すので、切り出してから読む。
  template <class W> [[gnu::always_inline]] bool read_digits(W& v, bool& minus, std::ptrdiff_t most) {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   const char *p= buf_.get() + pos_, *const e= buf_.get() + len_;
   minus= *p == '-';
   p+= minus || *p == '+';
   const char* const first= p;
   v= 0;
   for (unsigned long long w; p + 8 <= e && scanner_internal::digits8(p, w); p+= 8) v= v * 100000000 + W(w);
   while (p < e && unsigned(*p - '0') < 10) v= v * 10 + W(*p++ - '0');
   if (p == first || p - first > most) return false;
   while (p < e && !scanner_internal::is_white(*p)) ++p;  // 数字のあとに続く文字は、トークンの残りとして読み捨てる
   if (p == e) return false;
   pos_= std::size_t(p - buf_.get());
   return true;
  }
  // 符号と 10 進の桁を読む。型の幅を超えた分は 2^64 (128 bit の型なら 2^128) で切り捨てる。
  template <class T> T read_integer() {
   using U= std::make_unsigned_t<T>;
   std::conditional_t<(sizeof(T) <= 8), unsigned long long, scanner_internal::wide_unsigned> w;
   bool minus;
   if (read_digits(w, minus, PTRDIFF_MAX)) return T(minus ? U(0) - U(w) : U(w));
   const std::string_view s= next_token();
   std::size_t first= 0;
   bool neg= false;
   if (first < s.size() && (s[first] == '-' || s[first] == '+')) {
    neg= s[first] == '-';
    ++first;
   }
   if (first == s.size() || s[first] < '0' || s[first] > '9') scanner_internal::fail_token("整数のトークンが読めなかった。問題の入力の形を確かめる", s);
   scanner_internal::wide_unsigned v= 0;
   for (std::size_t i= first; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) v= v * 10 + scanner_internal::wide_unsigned(s[i] - '0');
   return T(neg ? U(0) - U(v) : U(v));
  }
  template <class T> T read_floating() {
   const std::string_view s= next_token();
   char small[64];
   std::string big;
   const char* p;
   if (s.size() < sizeof small) {
    std::memcpy(small, s.data(), s.size());
    small[s.size()]= '\0';
    p= small;
   } else {
    big.assign(s.data(), s.size());
    p= big.c_str();
   }
   char* end;
   T v;
   if constexpr (std::is_same_v<T, float>) v= std::strtof(p, &end);
   else if constexpr (std::is_same_v<T, double>) v= std::strtod(p, &end);
   else v= std::strtold(p, &end);
   if (end == p) scanner_internal::fail_token("浮動小数点数のトークンが読めなかった。問題の入力の形を確かめる", s);
   return v;
  }
  // 法を持つ整数の型。18 桁までは整数で読んでから剰余にし、長いトークンは桁ごとに法で畳む (10 万桁の数もそのまま読める)。
  template <class T> T read_modular() {
   unsigned long long v;
   bool minus;
   if (read_digits(v, minus, 18)) return T(minus ? -(long long)v : (long long)v);
   const std::string_view s= next_token();
   if constexpr (scanner_internal::has_read_v<T>) return T::read(s);
   std::size_t first= 0;
   bool neg= false;
   if (first < s.size() && (s[first] == '-' || s[first] == '+')) {
    neg= s[first] == '-';
    ++first;
   }
   if (first == s.size() || s[first] < '0' || s[first] > '9') scanner_internal::fail_token("整数のトークンが読めなかった。問題の入力の形を確かめる", s);
   const unsigned long long m= (unsigned long long)T::mod();
   unsigned long long r= 0;
   for (std::size_t i= first; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) r= (r * 10 + (unsigned long long)(s[i] - '0')) % m;
   return neg && r ? T(-(long long)r) : T((long long)r);
  }
};

// AVX2 の intrinsics の入口。x86_64 なら <immintrin.h>、ほかは SIMDe の <simde/x86/avx2.h> を読む。
// SIMDe の関数を intrinsics の名前で使うには、組む側が SIMDE_ENABLE_NATIVE_ALIASES を定義する。
// x86 は AVX2 を土台にし、ほかの処理系は SIMDe で同じソースを同じ道に通す。
// SIMD を使うヘッダは、機能マクロ (__AVX2__、__BMI2__ など) ではなく NEO_SIMD を見る。
// 機能マクロは pragma のあとでも立たないことがある (GCC 13 以前の C++) ため。
// fma と clmul もここで読む (mertens と GF2p64 が手で読んでいたものを畳んだ)。
#ifdef __x86_64__
#include <immintrin.h>
#else
#include <simde/x86/avx2.h>
#include <simde/x86/fma.h>
#include <simde/x86/clmul.h>
#endif
#define NEO_SIMD 1

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
namespace alloc_internal {
// 以下、生の領域と huge page を頼む vector の allocator。境目 (THRESH) は huge page を頼む大きさで、口のテンプレート引数にする。
// 丸めは境目から決める。境目が 2 MB 未満なら長さを 2 MB の倍数にし (2 MB の huge page を 1 枚以上載せるため)、2 MB なら
// 4 KB の倍数にする。StaggerAlloc だけは、ずらした先頭を 2 MB 境界に切り下げて返すので、境目によらず長さを 2 MB の倍数にする。
// 0 で埋める領域 (ZERO) は Linux では mmap の 0 のページに頼り、2 MB 未満と mmap に失敗したときは calloc にする。
// 0 で埋めない領域は Linux では mmap に置き、2 MB 未満と mmap に失敗したときは new T[n] にする。
constexpr std::size_t HPAGE= std::size_t(1) << 21, PG= 4096;
template <std::size_t THRESH> constexpr std::size_t raw_round= THRESH < HPAGE ? HPAGE : PG;
#ifdef __linux__
// 2 MB 余分に mmap して 2 MB 境界に揃え、前後を munmap で切り、huge page を頼む。失敗したら nullptr を返す。
[[gnu::always_inline]] inline void* mmap_hpage(std::size_t len) {
 void* m= mmap(nullptr, len + HPAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
 if(m == MAP_FAILED) return nullptr;
 char *q= static_cast<char*>(m), *a= reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(q) + HPAGE - 1) & ~(HPAGE - 1));
 if(a != q) munmap(q, a - q);
 munmap(a + len, q + HPAGE - a);
 madvise(a, len, MADV_HUGEPAGE);
 return a;
}
#endif
// 1 本の mmap を切り分けて使う、T の n 個分の生の領域。先頭は 2 MB 境界に揃える。
template <class T= unsigned, bool ZERO= false, bool POPULATE= false, std::size_t THRESH= HPAGE>
class RawRegion {
public:
 T* p= nullptr;
#ifdef __linux__
 std::size_t mapped= 0;  // mmap で取った大きさ
#endif
private:
 void release() {
#ifdef __linux__
  if(mapped) {
   munmap(p, mapped);
   return;
  }
#endif
  if constexpr(ZERO) std::free(p);
  else delete[] p;
 }
public:
 RawRegion()= default;
 explicit RawRegion(std::size_t n) { allocate(n); }
 void allocate(std::size_t n) {
  const std::size_t bytes= n * sizeof(T);
#ifdef __linux__
  if(bytes >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   const std::size_t b= (bytes + R - 1) & ~(R - 1);
   if(void* a= mmap_hpage(b)) {
    if constexpr(POPULATE) madvise(a, b, 23);  // MADV_POPULATE_WRITE (Linux 5.14 から。古い kernel では何もしない)
    p= reinterpret_cast<T*>(a), mapped= b;
    return;
   }
  }
#endif
  if constexpr(ZERO) p= static_cast<T*>(std::calloc(bytes ? bytes : 1, 1));
  else p= new T[n];
 }
 ~RawRegion() { release(); }
 RawRegion(const RawRegion&)= delete;
 RawRegion& operator=(const RawRegion&)= delete;
 RawRegion(RawRegion&& o) noexcept: p(o.p) {
#ifdef __linux__
  mapped= o.mapped, o.mapped= 0;
#endif
  o.p= nullptr;
 }
 RawRegion& operator=(RawRegion&& o) noexcept {
  if(this != &o) {
   release();
   p= o.p, o.p= nullptr;
#ifdef __linux__
   mapped= o.mapped, o.mapped= 0;
#endif
  }
  return *this;
 }
 T* get() const { return p; }
};
// 2 MB 以上の確保を、Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む vector の allocator。境目と丸めは RawRegion と同じで、
// 2 MB 未満と Linux 以外は std::allocator<T> に任せる (alignas 付きの型は型の揃えになる)。
template <class T, std::size_t THRESH= HPAGE> struct MmapAlloc {
 using value_type= T;
 template <class U> struct rebind {
  using other= MmapAlloc<U, THRESH>;
 };
 MmapAlloc()= default;
 template <class U> MmapAlloc(const MmapAlloc<U, THRESH>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   const std::size_t bytes= (n * sizeof(T) + R - 1) & ~(R - 1);
   void* a= mmap_hpage(bytes);
   if(!a) throw std::bad_alloc();
   return reinterpret_cast<T*>(a);
  }
#endif
  return std::allocator<T>().allocate(n);
 }
 void deallocate(T* p, std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   munmap(p, (n * sizeof(T) + R - 1) & ~(R - 1));
   return;
  }
#endif
  std::allocator<T>().deallocate(p, n);
 }
 template <class U> bool operator==(const MmapAlloc<U, THRESH>&) const { return true; }
 template <class U> bool operator!=(const MmapAlloc<U, THRESH>&) const { return false; }
};
// resize で新しい要素を 0 で埋めない MmapAlloc (どの要素も使う前に必ず書く配列用)。
template <class T, std::size_t THRESH= HPAGE> struct MmapAllocNoInit: MmapAlloc<T, THRESH> {
 using value_type= T;
 template <class U> struct rebind {
  using other= MmapAllocNoInit<U, THRESH>;
 };
 MmapAllocNoInit()= default;
 template <class U> MmapAllocNoInit(const MmapAllocNoInit<U, THRESH>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const MmapAllocNoInit<U, THRESH>&) const { return true; }
};
// 確保ごとに先頭をずらす vector の allocator。Tag ごとに数え方を分け、k 回目は (k mod 16) * (2048 + 64) byte ずらす。
// 同じ添字で引く配列がどれも 2 MB 境界から始まると、同じ添字の要素がキャッシュの同じ組を取り合うので、ずらす。
// ずらした分は 2 MB 未満なので、返すときは 2 MB 境界へ切り下げて先頭に戻す。
template <class Tag> inline unsigned stagger_count= 0;
template <class T, class Tag= void> struct StaggerAlloc {
 using value_type= T;
 static constexpr std::size_t STEP= 2048 + 64;
 template <class U> struct rebind {
  using other= StaggerAlloc<U, Tag>;
 };
 StaggerAlloc()= default;
 template <class U> StaggerAlloc(const StaggerAlloc<U, Tag>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= HPAGE) {
   const std::size_t off= (stagger_count<Tag>++ % 16) * STEP, len= (n * sizeof(T) + off + HPAGE - 1) & ~(HPAGE - 1);
   void* a= mmap_hpage(len);
   if(!a) throw std::bad_alloc();
   return reinterpret_cast<T*>(static_cast<char*>(a) + off);
  }
#endif
  return static_cast<T*>(::operator new(n * sizeof(T)));
 }
 void deallocate(T* p, [[maybe_unused]] std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= HPAGE) {
   char* a= reinterpret_cast<char*>(reinterpret_cast<std::uintptr_t>(p) & ~std::uintptr_t(HPAGE - 1));
   munmap(a, (n * sizeof(T) + (reinterpret_cast<char*>(p) - a) + HPAGE - 1) & ~(HPAGE - 1));
   return;
  }
#endif
  ::operator delete(p);
 }
 template <class U> bool operator==(const StaggerAlloc<U, Tag>&) const { return true; }
 template <class U> bool operator!=(const StaggerAlloc<U, Tag>&) const { return false; }
};
// resize で新しい要素を 0 で埋めない StaggerAlloc (待ち行列や印の配列用)。
template <class T, class Tag= void> struct StaggerAllocNoInit: StaggerAlloc<T, Tag> {
 using value_type= T;
 template <class U> struct rebind {
  using other= StaggerAllocNoInit<U, Tag>;
 };
 StaggerAllocNoInit()= default;
 template <class U> StaggerAllocNoInit(const StaggerAllocNoInit<U, Tag>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const StaggerAllocNoInit<U, Tag>&) const { return true; }
};
// 0 で埋まった bytes byte の領域を取る。2 MB 以上なら Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼み、mapped を true にする。
inline void* alloc_zero(std::size_t bytes, bool& mapped) {
 mapped= false;
#ifdef __linux__
 if(bytes >= HPAGE) {
  if(void* a= mmap_hpage(bytes)) {
   mapped= true;
   return a;
  }
 }
#endif
 return std::calloc(bytes, 1);
}
inline void free_zero(void* p, [[maybe_unused]] std::size_t bytes, [[maybe_unused]] bool mapped) {
#ifdef __linux__
 if(mapped) {
  munmap(p, bytes);
  return;
 }
#endif
 std::free(p);
}
#ifdef __linux__
// [p, p + bytes) の内側にある 2 MB の区切りに huge page を頼み、ページの区切りをまとめて用意させる。
[[gnu::always_inline]] inline void madvise_huge_populate(void* p, std::size_t bytes) {
 const std::uintptr_t s= reinterpret_cast<std::uintptr_t>(p), e= s + bytes;
 const std::uintptr_t hs= (s + HPAGE - 1) & ~(HPAGE - 1), he= e & ~(HPAGE - 1);
 if(hs < he) madvise(reinterpret_cast<void*>(hs), he - hs, MADV_HUGEPAGE);
 const std::uintptr_t ps= (s + PG - 1) & ~(PG - 1), pe= e & ~(PG - 1);
 if(ps < pe) madvise(reinterpret_cast<void*>(ps), pe - ps, 23);  // MADV_POPULATE_WRITE
}
#endif
// v に n 個分の領域を取り (中身はまだ書かない)、Linux ではその領域のページに huge page を頼む。vector の領域は 2 MB 境界から始まるとは
// 限らないので、huge page に載るのは領域の内側にある 2 MB の区切りだけになる。
template <class T> inline void reserve_huge(std::vector<T>& v, std::size_t n) {
 v.reserve(n);
#ifdef __linux__
 const std::uintptr_t b= reinterpret_cast<std::uintptr_t>(v.data()) & ~std::uintptr_t(4095), e= (reinterpret_cast<std::uintptr_t>(v.data() + n) + 4095) & ~std::uintptr_t(4095);
 if(b < e) madvise(reinterpret_cast<void*>(b), e - b, MADV_HUGEPAGE);
#endif
}
// 長さ n の返す列。2^19 byte 以上なら、確保だけしてから 2 MB 境界に揃った中の部分に huge page を頼み、ページの境界に揃った中の部分を
// まとめて用意させてから 0 で埋める (返す vector は std::allocator で確保するしかないので、この順にする)。
template <class T> std::vector<T> make_huge_vector(std::size_t n) {
 std::vector<T> v;
#ifdef __linux__
 if(n * sizeof(T) >= (std::size_t(1) << 19)) {
  v.reserve(n);
  madvise_huge_populate(v.data(), n * sizeof(T));
 }
#endif
 v.resize(n);
 return v;
}
// 容量 n、長さ 0 の返す列 (n 個まで push_back で詰める用)。2^19 byte 以上なら、確保だけしてから 2 MB 境界に揃った中の部分に
// huge page を頼み、ページの境界に揃った中の部分をまとめて用意させる。
template <class T> std::vector<T> make_huge_reserved(std::size_t n) {
 std::vector<T> v;
 v.reserve(n);
#ifdef __linux__
 if(n * sizeof(T) >= (std::size_t(1) << 19)) madvise_huge_populate(v.data(), n * sizeof(T));
#endif
 return v;
}
}  // namespace alloc_internal

// int の順序付き集合。B+ 木で、葉はキーを 63 個まで昇順に持って前後の葉とつなぎ、内部の節点は子を 63 個まで持って、子ごとに
// 部分木のキーの最大を持つ。キーで下りるときは、最大の列のうち x 未満 (または x 以下) のものの数を AVX2 で 8 個ずつ比べて
// 数え、子を選ぶ。入れて 64 個になった節点は半分に割り、除いて空になった節点は親から外す (隣と併せることはしない)。
// Counted = true なら k 番目と x 以下の個数も引ける。内部の節点は子ごとの部分木の個数と、子を 8 個ずつに分けた組の累積を
// 持ち、k 番目は組の累積を 1 回比べて組を選んでから組の中の累積をレジスタで作って選び、x 以下の個数は組の累積に組の中の
// 手前の和を足す。どちらも分岐を使わない。入れるときと除くときは、子の個数 1 つと組の累積 8 個を足し引きする。
// Counted = false はこれらを持たず、その分だけ入れる・除くが安い。葉と節点の配列のうち 2 MB 以上のものは、Linux では
// 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む。procon-judge の yosupo-ordered-set で書き比べた bptree_c8b を写したもの。
namespace ordered_set_internal {
constexpr int B= 64, FILL= 48;
struct alignas(64) Leaf {
 int key[B];
 int n, prv, nxt;
};
struct alignas(64) InnerN {
 int mx[B], ch[B];
 int n;
};
struct alignas(64) InnerC {
 int mx[B], ch[B];
 int cnt[B];  // 子ごとの部分木の個数。n より後ろは 0
 int gc[9];   // gc[g] は cnt[0, 8g) の和
 int n;
};
// 昇順の a[0, n) のうち x 未満のものの個数。
inline int count_lt(const int* a, int n, int x) {
 const __m256i vx= _mm256_set1_epi32(x);
 int c= 0;
 for(int i= 0; i < n; i+= 8) {
  unsigned m= _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(vx, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + i)))));
  if(n - i < 8) m&= (1u << (n - i)) - 1;
  c+= __builtin_popcount(m);
 }
 return c;
}
// 昇順の a[0, n) のうち x 以下のものの個数。
inline int count_le(const int* a, int n, int x) {
 const __m256i vx= _mm256_set1_epi32(x);
 int c= 0;
 for(int i= 0; i < n; i+= 8) {
  unsigned m= ~_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + i)), vx))) & 0xff;
  if(n - i < 8) m&= (1u << (n - i)) - 1;
  c+= __builtin_popcount(m);
 }
 return c;
}
inline int sum8(const int* a) {
 int s= 0;
 for(int i= 0; i < 8; ++i) s+= a[i];
 return s;
}
// 子の個数を見直して組の累積を作る。n より後ろの個数は 0 にする。
inline void regroup(InnerC& t) {
 std::memset(t.cnt + t.n, 0, (B - t.n) * sizeof(int));
 t.gc[0]= 0;
 for(int g= 0, c= 0; g < 8; ++g) t.gc[g + 1]= c+= sum8(t.cnt + g * 8);
}
// 子 i を含む組から後ろの累積 gc[i / 8 + 1, 9) に d を足す。
inline void add_group(InnerC& t, int i, int d) {
 const __m256i idx= _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7), from= _mm256_set1_epi32(i / 8 - 1);
 __m256i* p= reinterpret_cast<__m256i*>(t.gc + 1);
 _mm256_storeu_si256(p, _mm256_add_epi32(_mm256_loadu_si256(p), _mm256_and_si256(_mm256_cmpgt_epi32(idx, from), _mm256_set1_epi32(d))));
}
// p[0, r) の和 (r は 0 以上 7 以下)。
inline int group_prefix(const int* p, int r) {
 const __m256i idx= _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
 const __m256i v= _mm256_and_si256(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(p)), _mm256_cmpgt_epi32(_mm256_set1_epi32(r), idx));
 __m128i s= _mm_add_epi32(_mm256_castsi256_si128(v), _mm256_extracti128_si256(v, 1));
 s= _mm_add_epi32(s, _mm_shuffle_epi32(s, 0x4e));
 s= _mm_add_epi32(s, _mm_shuffle_epi32(s, 0xb1));
 return _mm_cvtsi128_si32(s);
}
// p[0, 8) の先頭からの和が k を超える最初の位置 j を返し、k から p[0, j) の和を引く。p の和は k より大きい。
inline int group_find(const int* p, int& k) {
 const __m256i x= _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
 __m256i v= _mm256_add_epi32(x, _mm256_slli_si256(x, 4));
 v= _mm256_add_epi32(v, _mm256_slli_si256(v, 8));
 v= _mm256_add_epi32(v, _mm256_blend_epi32(_mm256_setzero_si256(), _mm256_permutevar8x32_epi32(v, _mm256_set1_epi32(3)), 0xf0));
 const int j= __builtin_ctz(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(v, _mm256_set1_epi32(k)))));
 k-= _mm_cvtsi128_si32(_mm256_castsi256_si128(_mm256_permutevar8x32_epi32(_mm256_sub_epi32(v, x), _mm256_set1_epi32(j))));
 return j;
}
}
template <bool Counted= true> class OrderedSet {
 using Leaf= ordered_set_internal::Leaf;
 using Inner= std::conditional_t<Counted, ordered_set_internal::InnerC, ordered_set_internal::InnerN>;
 static constexpr int B= ordered_set_internal::B, FILL= ordered_set_internal::FILL;
 std::vector<Leaf, alloc_internal::MmapAlloc<Leaf>> lf;
 std::vector<Inner, alloc_internal::MmapAlloc<Inner>> in;
 std::vector<int> flf, fin;  // 空いた葉と節点
 int root, h, total;         // h は根の高さ (0 なら根が葉)
 int path[16], pos[16];      // 段 d の通った節点と、その中で選んだ子
 int new_leaf() {
  if(!flf.empty()) {
   const int v= flf.back();
   flf.pop_back();
   return v;
  }
  lf.emplace_back();
  return int(lf.size()) - 1;
 }
 int new_inner() {
  if(!fin.empty()) {
   const int v= fin.back();
   fin.pop_back();
   return v;
  }
  in.emplace_back();
  return int(in.size()) - 1;
 }
 static void regroup(Inner& t) {
  if constexpr(Counted) ordered_set_internal::regroup(t);
 }
 // 段 d - 1 の節点 l を割って r を作ったので、段 d の親に r を足す。lc と rc は 2 つの部分木の個数 (Counted のときだけ使う)。
 void push_up(int d, int l, int lc, int lm, int r, int rc, int rm) {
  if(d > h) {
   const int v= new_inner();
   Inner& t= in[v];
   t.n= 2, t.ch[0]= l, t.ch[1]= r, t.mx[0]= lm, t.mx[1]= rm;
   if constexpr(Counted) t.cnt[0]= lc, t.cnt[1]= rc;
   regroup(t);
   root= v, ++h;
   return;
  }
  const int v= path[d], i= pos[d];
  {
   Inner& t= in[v];
   const int k= t.n - i - 1;
   std::memmove(t.ch + i + 2, t.ch + i + 1, k * sizeof(int));
   std::memmove(t.mx + i + 2, t.mx + i + 1, k * sizeof(int));
   t.mx[i]= lm, t.ch[i + 1]= r, t.mx[i + 1]= rm;
   if constexpr(Counted) std::memmove(t.cnt + i + 2, t.cnt + i + 1, k * sizeof(int)), t.cnt[i]= lc, t.cnt[i + 1]= rc;
   if(++t.n < B) return regroup(t);
  }
  const int u= new_inner();
  Inner &T= in[v], &U= in[u];
  T.n= U.n= B / 2;
  std::memcpy(U.ch, T.ch + B / 2, B / 2 * sizeof(int));
  std::memcpy(U.mx, T.mx + B / 2, B / 2 * sizeof(int));
  int tc= 0, uc= 0;
  if constexpr(Counted) {
   std::memcpy(U.cnt, T.cnt + B / 2, B / 2 * sizeof(int));
   regroup(T), regroup(U);
   tc= T.gc[8], uc= U.gc[8];
  }
  push_up(d + 1, v, tc, T.mx[B / 2 - 1], u, uc, U.mx[B / 2 - 1]);
 }
 void split_leaf(int v) {
  const int u= new_leaf();
  Leaf &L= lf[v], &R= lf[u];
  R.n= L.n= B / 2;
  std::memcpy(R.key, L.key + B / 2, B / 2 * sizeof(int));
  R.prv= v, R.nxt= L.nxt, L.nxt= u;
  if(R.nxt >= 0) lf[R.nxt].prv= u;
  push_up(1, v, B / 2, L.key[B / 2 - 1], u, B / 2, R.key[B / 2 - 1]);
 }
 // 段 d の pos[d] 番目の子の部分木の最大が m に変わったので、上へ直す。
 void fix_max(int d, int m) {
  for(; d <= h; ++d) {
   Inner& t= in[path[d]];
   t.mx[pos[d]]= m;
   if(pos[d] != t.n - 1) return;
  }
 }
 // 段 d の pos[d] 番目の子 (空になった) を外す。
 void remove_child(int d) {
  const int v= path[d], i= pos[d];
  Inner& t= in[v];
  const int k= t.n - i - 1;
  std::memmove(t.ch + i, t.ch + i + 1, k * sizeof(int));
  std::memmove(t.mx + i, t.mx + i + 1, k * sizeof(int));
  if constexpr(Counted) std::memmove(t.cnt + i, t.cnt + i + 1, k * sizeof(int));
  --t.n;
  regroup(t);
  if(t.n == 0) {
   fin.push_back(v);
   if(d < h) return remove_child(d + 1);
   root= new_leaf(), h= 0;
   lf[root].n= 0, lf[root].prv= lf[root].nxt= -1;
   return;
  }
  if(i == t.n) fix_max(d + 1, t.mx[t.n - 1]);
  while(h > 0 && in[root].n == 1) fin.push_back(root), root= in[root].ch[0], --h;
 }
 // x 未満 (LE なら x 以下) の要素の個数。
 template <bool LE> int rank(int x) const {
  static_assert(Counted, "rank needs OrderedSet<true>");
  int c= 0, v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   const int i= LE ? ordered_set_internal::count_le(t.mx, t.n, x) : ordered_set_internal::count_lt(t.mx, t.n, x);
   if(i == t.n) return c + t.gc[8];
   c+= t.gc[i / 8] + ordered_set_internal::group_prefix(t.cnt + i / 8 * 8, i % 8), v= t.ch[i];
  }
  const Leaf& L= lf[v];
  return c + (LE ? ordered_set_internal::count_le(L.key, L.n, x) : ordered_set_internal::count_lt(L.key, L.n, x));
 }
public:
 OrderedSet(): OrderedSet(std::vector<int>()) {}
 // a の要素からなる集合を作る。a は狭義単調増加。
 explicit OrderedSet(const std::vector<int>& a): h(0), total(a.size()) {
  const int n= a.size();
  lf.reserve(n / FILL + 2), in.reserve(n / FILL / FILL + 8);
  std::vector<int> ids, mxs, cnts;
  for(int i= 0; i < n || i == 0; i+= FILL) {
   const int v= new_leaf(), m= std::min(FILL, n - i);
   Leaf& L= lf[v];
   L.n= m, L.prv= ids.empty() ? -1 : ids.back(), L.nxt= -1;
   if(m > 0) std::memcpy(L.key, a.data() + i, m * sizeof(int));
   if(!ids.empty()) lf[ids.back()].nxt= v;
   ids.push_back(v), mxs.push_back(m ? L.key[m - 1] : 0), cnts.push_back(m);
  }
  while(ids.size() > 1) {
   std::vector<int> ids2, mxs2, cnts2;
   for(std::size_t i= 0; i < ids.size(); i+= FILL) {
    const int v= new_inner(), m= std::min<int>(FILL, ids.size() - i);
    Inner& t= in[v];
    t.n= m;
    int c= 0;
    for(int j= 0; j < m; ++j) {
     t.ch[j]= ids[i + j], t.mx[j]= mxs[i + j], c+= cnts[i + j];
     if constexpr(Counted) t.cnt[j]= cnts[i + j];
    }
    regroup(t);
    ids2.push_back(v), mxs2.push_back(t.mx[m - 1]), cnts2.push_back(c);
   }
   ids.swap(ids2), mxs.swap(mxs2), cnts.swap(cnts2), ++h;
  }
  root= ids[0];
 }
 int size() const { return total; }
 bool empty() const { return total == 0; }
 bool contains(int x) const {
  int v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   const int i= ordered_set_internal::count_lt(t.mx, t.n, x);
   if(i == t.n) return false;
   v= t.ch[i];
  }
  const Leaf& L= lf[v];
  const int j= ordered_set_internal::count_lt(L.key, L.n, x);
  return j < L.n && L.key[j] == x;
 }
 // x を入れる。入ったら true、既にあれば false。
 bool insert(int x) {
  int v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   int i= ordered_set_internal::count_lt(t.mx, t.n, x);
   if(i == t.n) i= t.n - 1;
   path[d]= v, pos[d]= i, v= t.ch[i];
  }
  Leaf& L= lf[v];
  const int j= ordered_set_internal::count_lt(L.key, L.n, x);
  if(j < L.n && L.key[j] == x) return false;
  std::memmove(L.key + j + 1, L.key + j, (L.n - j) * sizeof(int));
  L.key[j]= x, ++L.n, ++total;
  for(int d= 1; d <= h; ++d) {
   Inner& t= in[path[d]];
   if constexpr(Counted) ++t.cnt[pos[d]], ordered_set_internal::add_group(t, pos[d], 1);
   if(t.mx[pos[d]] < x) t.mx[pos[d]]= x;
  }
  if(L.n == B) split_leaf(v);
  return true;
 }
 // x を除く。除いたら true、無ければ false。
 bool erase(int x) {
  int v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   const int i= ordered_set_internal::count_lt(t.mx, t.n, x);
   if(i == t.n) return false;
   path[d]= v, pos[d]= i, v= t.ch[i];
  }
  Leaf& L= lf[v];
  const int j= ordered_set_internal::count_lt(L.key, L.n, x);
  if(j == L.n || L.key[j] != x) return false;
  std::memmove(L.key + j, L.key + j + 1, (L.n - j - 1) * sizeof(int));
  --L.n, --total;
  if constexpr(Counted)
   for(int d= 1; d <= h; ++d) {
    Inner& t= in[path[d]];
    --t.cnt[pos[d]], ordered_set_internal::add_group(t, pos[d], -1);
   }
  if(L.n > 0) {
   if(j == L.n) fix_max(1, L.key[L.n - 1]);
   return true;
  }
  if(h == 0) return true;
  if(L.prv >= 0) lf[L.prv].nxt= L.nxt;
  if(L.nxt >= 0) lf[L.nxt].prv= L.prv;
  flf.push_back(v);
  remove_child(1);
  return true;
 }
 // x 以下で最大の要素。
 std::optional<int> prev(int x) const {
  int v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   const int i= ordered_set_internal::count_le(t.mx, t.n, x);
   if(i == t.n) return t.mx[t.n - 1];
   v= t.ch[i];
  }
  const Leaf& L= lf[v];
  if(const int j= ordered_set_internal::count_le(L.key, L.n, x)) return L.key[j - 1];
  if(L.prv >= 0) return lf[L.prv].key[lf[L.prv].n - 1];
  return std::nullopt;
 }
 // x 以上で最小の要素。
 std::optional<int> next(int x) const {
  int v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   const int i= ordered_set_internal::count_lt(t.mx, t.n, x);
   if(i == t.n) return std::nullopt;
   v= t.ch[i];
  }
  const Leaf& L= lf[v];
  const int j= ordered_set_internal::count_lt(L.key, L.n, x);
  if(j == L.n) return std::nullopt;
  return L.key[j];
 }
 // 小さい方から k 番目 (0 始まり) の要素。Counted のときだけ使える。
 std::optional<int> kth(int k) const {
  static_assert(Counted, "kth needs OrderedSet<true>");
  if(k < 0 || k >= total) return std::nullopt;
  int v= root;
  for(int d= h; d > 0; --d) {
   const Inner& t= in[v];
   const int g= ordered_set_internal::count_le(t.gc + 1, 8, k);
   k-= t.gc[g];
   v= t.ch[g * 8 + ordered_set_internal::group_find(t.cnt + g * 8, k)];
  }
  return lf[v].key[k];
 }
 // x 未満の要素の個数。Counted のときだけ使える。
 int count_lt(int x) const { return rank<false>(x); }
 // x 以下の要素の個数。Counted のときだけ使える。
 int count_le(int x) const { return rank<true>(x); }
};


int main() {
  Scanner in;
  Printer out;
  int q;
  in >> q;
  struct Query {
    int type;
    long long x;
    int k;
  };
  std::vector<Query> qs(q);
  std::vector<long long> vals;
  vals.reserve(q);
  for (auto& qu : qs) {
    in >> qu.type >> qu.x;
    qu.k = 0;
    if (qu.type == 1)
      vals.push_back(qu.x);
    else
      in >> qu.k;
  }
  std::sort(vals.begin(), vals.end());
  vals.erase(std::unique(vals.begin(), vals.end()), vals.end());
  OrderedSet<true> os;
  std::vector<int> copies(vals.size(), 0);
  for (const auto& qu : qs) {
    if (qu.type == 1) {
      const int idx = int(std::lower_bound(vals.begin(), vals.end(), qu.x) - vals.begin());
      if (copies[idx] < 5) {
        os.insert(idx * 5 + copies[idx]);
        ++copies[idx];
      }
    } else if (qu.type == 2) {
      // qu.x 以下の要素の個数。値の順位が pos 未満のキーはすべて pos * 5 未満。
      const int pos = int(std::upper_bound(vals.begin(), vals.end(), qu.x) - vals.begin());
      const int count = os.count_le(pos * 5 - 1);
      if (count < qu.k)
        out << -1 << '\n';
      else
        out << vals[*os.kth(count - qu.k) / 5] << '\n';
    } else {
      // qu.x 未満の要素の個数。値の順位が pos 未満のキーはすべて pos * 5 未満。
      const int pos = int(std::lower_bound(vals.begin(), vals.end(), qu.x) - vals.begin());
      const int less = os.count_lt(pos * 5);
      if (os.size() - less < qu.k)
        out << -1 << '\n';
      else
        out << vals[*os.kth(less + qu.k - 1) / 5] << '\n';
    }
  }
}
