#pragma once
// 署名の DAG で表した静的な文字列 SignatureString。連結と分割と永続はまだ持たない試作で、口は PersistentString に寄せてある。
// locally consistent parsing (Mehlhorn, Sundar, Uhrig の乱数の局所極小) で、節の区切りを中身の近くだけで決める。
//
// 作り:
// - 文字 0〜255 は、ほかの署名を作る前に署名 1〜256 へ固定する。
// - それ以外の署名は、対 (a, b) と run (a, 回数) の辞書から作る。辞書は開番地法のハッシュ表で、鍵がぶつかった候補は子の署名の番号を比べて確かめる。したがって答えは厳密。
// - 組み立ては段を重ねる。各段で、同じ署名の連続を run にまとめ、署名ごとの優先度が両隣より小さい所で塊に切り、塊を左から対に畳む。
// - 優先度は署名の番号のハッシュで、段に依らず、署名ごとに固定。
// - 優先度が変えるのは塊の境界、段数、木の高さ、問い合わせで触る署名の数だけ。署名の展開 (中身) は変わらないので、同じ中身は同じ署名になり、一致、大小、LCP の答えは優先度に依らない (速さだけが変わる)。
// - 位置 i と j の LCP と大小は、根から i と j まで降りた残りの列を比べて求める。同じ署名は段が違っても展開が同じなので、繰り返しごと飛ばせる。段が食い違うときだけ 1 段降りる。
// - かかる時間は O(高さ) で、問い合わせで署名も節も作らない。
// - 署名の置き場と辞書はプロセスで 1 つ (PersistentString の置き場と同じ)。別の SignatureString どうしも比べられる。
#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace dynstr_internal {
using u64= std::uint64_t;

// 署名の節。type は 0 が文字、1 が対、2 が run。
//   type 0: a に文字の値 (0〜255)。len は 1、height は 0。
//   type 1: a と b は子の署名の番号。展開は val(a) + val(b)。
//   type 2: a は子の署名の番号、b は繰り返しの回数。展開は val(a) を b 回。
// first は展開の先頭の文字、len は展開の長さ、height は展開の木の高さ。
struct Sig {
 int type;
 int a;
 int b;
 int height;
 int len;
 int left_len;  // 左の子 (run なら子) の展開の長さ。降下で子の節を読まずに左右を選ぶため。
 unsigned char first;
};

inline u64 mix64(u64 z) {
 z+= 0x9E3779B97F4A7C15ull;
 z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
 z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
 return z ^ (z >> 31);
}

// 署名の優先度。署名の番号だけから決まり、段に依らない。乱数の種を変えたときの検査用に、定数を足せるようにしてある。
#ifndef DYNASTR_PRIORITY_SALT
#define DYNASTR_PRIORITY_SALT 0
#endif
inline u64 priority(int id) { return mix64(u64(id) * 0x9E3779B97F4A7C15ull + u64(DYNASTR_PRIORITY_SALT) * 0xD6E8FEB86659FD93ull); }

// 署名の置き場と、対と run の辞書。開番地法で、鍵がぶつかった候補は子の署名の番号を比べて確かめる。
struct SignatureTable {
 std::vector<Sig> sig;
 std::vector<int> pair_slot, run_slot;
 int pair_used= 0, run_used= 0;
 // 試作の測定用。直近の組み立ての段数。
 int levels= 0;

 SignatureTable() {
  sig.reserve(1 << 17);
  sig.push_back({-1, 0, 0, -1, 0, 0, 0});
  for(int c= 0; c < 256; ++c) sig.push_back({0, c, 0, 0, 1, 0, (unsigned char)c});
  pair_slot.assign(1 << 10, 0);
  run_slot.assign(1 << 10, 0);
 }

 int new_sig(int type, int a, int b, int height, int len, int left_len, unsigned char first) {
  sig.push_back({type, a, b, height, len, left_len, first});
  return int(sig.size()) - 1;
 }

 static u64 key_of(int a, int b) { return mix64((u64(unsigned(a)) << 32) | unsigned(b)); }

 void rehash(std::vector<int> &slot) {
  std::vector<int> old;
  old.swap(slot);
  slot.assign(old.size() * 2, 0);
  const int mask= int(slot.size()) - 1;
  for(int id: old)
   if(id) {
    int i= int(key_of(sig[id].a, sig[id].b)) & mask;
    while(slot[i]) i= (i + 1) & mask;
    slot[i]= id;
   }
 }

 // type 1 (対) か type 2 (run) の署名を辞書から引く。無ければ作る。
 int intern(int type, int a, int b) {
  std::vector<int> &slot= type == 1 ? pair_slot : run_slot;
  int &used= type == 1 ? pair_used : run_used;
  const int mask= int(slot.size()) - 1;
  int i= int(key_of(a, b)) & mask;
  for(;;) {
   const int id= slot[i];
   if(id == 0) break;
   if(sig[id].a == a && sig[id].b == b) return id;
   i= (i + 1) & mask;
  }
  const int h= type == 1 ? std::max(sig[a].height, sig[b].height) + 1 : sig[a].height + 1;
  const int len= type == 1 ? sig[a].len + sig[b].len : sig[a].len * b;
  const int id= new_sig(type, a, b, h, len, sig[a].len, sig[a].first);
  slot[i]= id;
  if(++used * 2 > int(slot.size())) rehash(slot);
  return id;
 }

 int pair_sig(int a, int b) { return intern(1, a, b); }
 int run_sig(int a, int count) { return intern(2, a, count); }
};

// 署名の置き場。試作なので、プロセスで 1 つを共有する。
inline SignatureTable &sig_table() {
 static SignatureTable table;
 return table;
}

// 文字列の署名の列から根の署名を作る。各段で run、優先度の局所極小の塊、塊の左からの対への畳み込みを繰り返す。
inline int build_root(std::string_view s) {
 SignatureTable &tb= sig_table();
 const int n= int(s.size());
 tb.levels= 0;
 if(n == 0) return 0;
 std::vector<int> cur(n), nxt, rle;
 for(int i= 0; i < n; ++i) cur[i]= 1 + (unsigned char)s[i];
 std::vector<u64> pri;
 while(cur.size() > 1) {
  ++tb.levels;
  // 同じ署名の連続を run にまとめる。
  const int m= int(cur.size());
  rle.clear();
  for(int i= 0; i < m;) {
   int j= i + 1;
   while(j < m && cur[j] == cur[i]) ++j;
   rle.push_back(j - i == 1 ? cur[i] : tb.run_sig(cur[i], j - i));
   i= j;
  }
  const int k= int(rle.size());
  if(k == 1) {
   cur.swap(rle);
   break;
  }
  // 優先度の局所極小で塊に切る。両端は必ず塊の始まりにする。
  pri.resize(k);
  for(int i= 0; i < k; ++i) pri[i]= priority(rle[i]);
  nxt.clear();
  nxt.reserve(k / 2 + 1);
  int i= 0;
  for(;;) {
   int j= i + 1;
   while(j < k) {
    if(j + 1 < k) {
     const int x= rle[j], l= rle[j - 1], r= rle[j + 1];
     const bool less_left= pri[j] != pri[j - 1] ? pri[j] < pri[j - 1] : x < l;
     const bool less_right= pri[j] != pri[j + 1] ? pri[j] < pri[j + 1] : x < r;
     if(less_left && less_right) break;
    }
    ++j;
   }
   int cs= rle[i];
   for(int q= i + 1; q < j; ++q) cs= tb.pair_sig(cs, rle[q]);
   nxt.push_back(cs);
   if(j >= k) break;
   i= j;
  }
  cur.swap(nxt);
 }
 return cur[0];
}

// 展開の列の 1 個。署名 s の展開を mult 回並べたものを、段 lvl の記号として持つ。
// lvl が署名の高さより上なら、同じ展開を 1 段下の記号として持つだけ (塊に畳まれずに上の段へ運ばれた記号)。
struct Seg {
 int s;
 int lvl;
 int mult;
};

// 試作の測定用。DYNASTR_STACK_STATS を立てたときだけ、スタックの深さの最大と展開の回数を数える。
#ifdef DYNASTR_STACK_STATS
inline int stack_max= 0;
inline long long expand_count= 0;
#endif

// スタックの上 (左端) の 1 個を開く。
inline void expand_top(const std::vector<Sig> &sig, Seg *st, int &n) {
#ifdef DYNASTR_STACK_STATS
 ++expand_count;
#endif
 const Seg t= st[--n];
 const Sig &u= sig[t.s];
 if(t.lvl > u.height) {
  // 運ばれた記号は、どの段でも同じ展開なので、署名の高さまで一度に下げられる。
  st[n++]= {t.s, u.height, t.mult};
  return;
 }
 if(u.type == 0) {
  st[n++]= t;
  return;
 }
 if(u.type == 1) {
  if(t.mult > 1) st[n++]= {t.s, t.lvl, t.mult - 1};
  st[n++]= {u.b, t.lvl - 1, 1};
  st[n++]= {u.a, t.lvl - 1, 1};
  return;
 }
 st[n++]= {u.a, t.lvl - 1, t.mult * u.b};
}

// 2 本のスタックに要る大きさの上限。1 段あたり、右の兄弟と繰り返しの残りで 2 個、ほかに降下の列の分。
inline int stack_need(int h1, int h2) { return 4 * (std::max(h1, h2) + 2) + 4; }

inline void note_stack(int n) {
#ifdef DYNASTR_STACK_STATS
 if(n > stack_max) stack_max= n;
#else
 (void)n;
#endif
}

// 位置 pos までの降下。node の展開の pos 以降を左から右の順に out に積み、pos の文字を first に入れる。
// out は降下の順 (左から右) に並ぶので、スタックとして使う前に呼ぶ側で逆順にする。
inline void descend(const std::vector<Sig> &sig, int node, int lvl, int pos, Seg *out, int &cnt, unsigned char &first) {
 if(pos <= 0) {
  out[cnt++]= {node, lvl, 1};
  first= sig[node].first;
  return;
 }
 const Sig &u= sig[node];
 if(lvl > u.height) lvl= u.height;
 if(u.type == 1) {
  const int la= u.left_len;
  if(pos < la) {
   descend(sig, u.a, lvl - 1, pos, out, cnt, first);
   out[cnt++]= {u.b, lvl - 1, 1};
  } else {
   descend(sig, u.b, lvl - 1, pos - la, out, cnt, first);
  }
  return;
 }
 if(u.type == 2) {
  const int width= u.left_len;
  const int t= pos / width, r= pos % width;
  if(r == 0) {
   out[cnt++]= {u.a, lvl - 1, u.b - t};
   first= sig[u.a].first;
   return;
  }
  descend(sig, u.a, lvl - 1, r, out, cnt, first);
  if(u.b - t - 1 > 0) out[cnt++]= {u.a, lvl - 1, u.b - t - 1};
  return;
 }
 // 文字は pos > 0 を取り得ない。
 first= (unsigned char)u.a;
}

// [pos1, pos1 + lim) と [pos2, pos2 + lim) の LCP。返り値は lim 以下。
inline int lcp_core(const std::vector<Sig> &sig, int root1, int pos1, int root2, int pos2, int lim, Seg *x, Seg *y) {
 int nx= 0, ny= 0;
 unsigned char f1= 0, f2= 0;
 descend(sig, root1, sig[root1].height, pos1, x, nx, f1);
 descend(sig, root2, sig[root2].height, pos2, y, ny, f2);
 std::reverse(x, x + nx);
 std::reverse(y, y + ny);
 note_stack(nx);
 note_stack(ny);
 if(f1 != f2) return 0;
 int matched= 0;
 for(;;) {
  if(!nx || !ny) break;
  // 同じ署名は段が違っても展開が同じなので、段をそろえずに繰り返しごと飛ばせる。
  if(x[nx - 1].s == y[ny - 1].s) {
   Seg &a= x[nx - 1];
   Seg &b= y[ny - 1];
   const int t= std::min(a.mult, b.mult);
   matched+= t * sig[a.s].len;
   if(matched >= lim) return lim;
   a.mult-= t;
   b.mult-= t;
   if(!a.mult) --nx;
   if(!b.mult) --ny;
   continue;
  }
  note_stack(nx);
  note_stack(ny);
  // 署名が違うときだけ段をそろえる。
  if(x[nx - 1].lvl > y[ny - 1].lvl) {
   expand_top(sig, x, nx);
   continue;
  }
  if(y[ny - 1].lvl > x[nx - 1].lvl) {
   expand_top(sig, y, ny);
   continue;
  }
  const Seg &a= x[nx - 1];
  const Seg &b= y[ny - 1];
  if(sig[a.s].first != sig[b.s].first) return matched;
  expand_top(sig, x, nx);
  expand_top(sig, y, ny);
 }
 return matched;
}

// [pos1, pos1 + l1) と [pos2, pos2 + l2) の大小。前が小さければ -1、等しければ 0、大きければ 1。
inline int compare_core(const std::vector<Sig> &sig, int root1, int pos1, int l1, int root2, int pos2, int l2, Seg *x, Seg *y) {
 const int m= std::min(l1, l2);
 if(m == 0) return (l1 > l2) - (l1 < l2);
 int nx= 0, ny= 0;
 unsigned char f1= 0, f2= 0;
 descend(sig, root1, sig[root1].height, pos1, x, nx, f1);
 descend(sig, root2, sig[root2].height, pos2, y, ny, f2);
 std::reverse(x, x + nx);
 std::reverse(y, y + ny);
 note_stack(nx);
 note_stack(ny);
 if(f1 != f2) return f1 < f2 ? -1 : 1;
 int matched= 0;
 for(;;) {
  if(!nx || !ny) break;
  // 同じ署名は段が違っても展開が同じなので、段をそろえずに繰り返しごと飛ばせる。
  if(x[nx - 1].s == y[ny - 1].s) {
   Seg &a= x[nx - 1];
   Seg &b= y[ny - 1];
   const int t= std::min(a.mult, b.mult);
   matched+= t * sig[a.s].len;
   if(matched >= m) return (l1 > l2) - (l1 < l2);
   a.mult-= t;
   b.mult-= t;
   if(!a.mult) --nx;
   if(!b.mult) --ny;
   continue;
  }
  note_stack(nx);
  note_stack(ny);
  if(x[nx - 1].lvl > y[ny - 1].lvl) {
   expand_top(sig, x, nx);
   continue;
  }
  if(y[ny - 1].lvl > x[nx - 1].lvl) {
   expand_top(sig, y, ny);
   continue;
  }
  const Seg &a= x[nx - 1];
  const Seg &b= y[ny - 1];
  const unsigned char fa= sig[a.s].first, fb= sig[b.s].first;
  if(fa != fb) return fa < fb ? -1 : 1;
  expand_top(sig, x, nx);
  expand_top(sig, y, ny);
 }
 // 片方の範囲が尽きた。尽きた方が短く、短い方は長い方の接頭辞なので小さい。
 return nx == 0 ? (ny == 0 ? 0 : -1) : 1;
}

// スタックの大きさの見込み。これを超える高さのときだけ、置き場をヒープに取る。
inline constexpr int STACK_CAP= 1024;

inline int lcp_range(int root1, int pos1, int root2, int pos2, int lim) {
 if(lim <= 0) return 0;
 const std::vector<Sig> &sig= sig_table().sig;
 if(stack_need(sig[root1].height, sig[root2].height) <= STACK_CAP) {
  Seg x[STACK_CAP], y[STACK_CAP];
  return lcp_core(sig, root1, pos1, root2, pos2, lim, x, y);
 }
 std::vector<Seg> x(stack_need(sig[root1].height, sig[root2].height)), y(stack_need(sig[root1].height, sig[root2].height));
 return lcp_core(sig, root1, pos1, root2, pos2, lim, x.data(), y.data());
}

inline int compare_range(int root1, int pos1, int l1, int root2, int pos2, int l2) {
 const int m= std::min(l1, l2);
 if(m == 0) return (l1 > l2) - (l1 < l2);
 const std::vector<Sig> &sig= sig_table().sig;
 if(stack_need(sig[root1].height, sig[root2].height) <= STACK_CAP) {
  Seg x[STACK_CAP], y[STACK_CAP];
  return compare_core(sig, root1, pos1, l1, root2, pos2, l2, x, y);
 }
 std::vector<Seg> x(stack_need(sig[root1].height, sig[root2].height)), y(stack_need(sig[root1].height, sig[root2].height));
 return compare_core(sig, root1, pos1, l1, root2, pos2, l2, x.data(), y.data());
}
}  // namespace dynstr_internal

// 静的な署名の DAG で表した文字列。位置と長さは int で、0 <= 位置 <= size() を前提にする (std::string と同じく範囲は確かめない)。
// len を省くか負にするか末尾を超えるときは、末尾までを範囲にする (PersistentString と同じ)。
class SignatureString {
 public:
 SignatureString()= default;
 explicit SignatureString(std::string_view s): n_(int(s.size())), root_(dynstr_internal::build_root(s)) {}
 int size() const { return n_; }
 bool empty() const { return n_ == 0; }
 // 根の署名の展開の木の高さ。試作の測定用。
 int height() const {
  if(root_ == 0) return 0;
  return dynstr_internal::sig_table().sig[root_].height;
 }
 // 位置の文字。根から位置の子をたどる。
 char operator[](int k) const {
  const std::vector<dynstr_internal::Sig> &sig= dynstr_internal::sig_table().sig;
  int node= root_, lvl= sig[root_].height;
  for(;;) {
   const dynstr_internal::Sig &u= sig[node];
   if(u.type == 0) return char(u.a);
   if(lvl > u.height) {
    --lvl;
    continue;
   }
   if(u.type == 1) {
    if(k < sig[u.a].len) {
     node= u.a;
    } else {
     k-= sig[u.a].len;
     node= u.b;
    }
    --lvl;
   } else {
    k%= sig[u.a].len;
    node= u.a;
    --lvl;
   }
  }
 }
 // 展開を先頭から並べる。
 std::string to_string() const {
  std::string out;
  out.reserve(n_);
  if(root_ == 0) return out;
  const std::vector<dynstr_internal::Sig> &sig= dynstr_internal::sig_table().sig;
  if(dynstr_internal::stack_need(sig[root_].height, 0) <= dynstr_internal::STACK_CAP) {
   dynstr_internal::Seg st[dynstr_internal::STACK_CAP];
   to_string_core(sig, root_, st, out);
  } else {
   std::vector<dynstr_internal::Seg> st(dynstr_internal::stack_need(sig[root_].height, 0));
   to_string_core(sig, root_, st.data(), out);
  }
  return out;
 }
 // 全体の大小と LCP。
 int compare(const SignatureString &o) const { return compare(0, -1, o, 0, -1); }
 int lcp(const SignatureString &o) const { return lcp(0, o, 0); }
 // [pos1, pos1 + len1) と o の [pos2, pos2 + len2) の大小。
 int compare(int pos1, int len1, const SignatureString &o, int pos2, int len2) const {
  const int l1= len1 < 0 || pos1 + len1 > n_ ? n_ - pos1 : len1;
  const int l2= len2 < 0 || pos2 + len2 > o.n_ ? o.n_ - pos2 : len2;
  if(this == &o && pos1 == pos2 && l1 == l2) return 0;
  return dynstr_internal::compare_range(root_, pos1, l1, o.root_, pos2, l2);
 }
 // [pos1, pos1 + len1) と o の全体の大小。
 int compare(int pos1, int len1, const SignatureString &o) const { return compare(pos1, len1, o, 0, o.n_); }
 // [i, size()) と o の [j, size()) の LCP。
 int lcp(int i, const SignatureString &o, int j) const {
  const int lim= std::min(n_ - i, o.n_ - j);
  if(this == &o && i == j) return lim;
  return dynstr_internal::lcp_range(root_, i, o.root_, j, lim);
 }
 // 自分の接尾辞 i と j の LCP。
 int lcp(int i, int j) const { return lcp(i, *this, j); }
 private:
 static void to_string_core(const std::vector<dynstr_internal::Sig> &sig, int root, dynstr_internal::Seg *st, std::string &out) {
  int ns= 0;
  st[ns++]= {root, sig[root].height, 1};
  while(ns) {
   const dynstr_internal::Seg t= st[--ns];
   const dynstr_internal::Sig &u= sig[t.s];
   if(t.lvl > u.height) {
    st[ns++]= {t.s, t.lvl - 1, t.mult};
    continue;
   }
   if(u.type == 0) {
    out.append(std::size_t(t.mult), char(u.a));
    continue;
   }
   if(u.type == 1) {
    if(t.mult > 1) st[ns++]= {t.s, t.lvl, t.mult - 1};
    st[ns++]= {u.b, t.lvl - 1, 1};
    st[ns++]= {u.a, t.lvl - 1, 1};
    continue;
   }
   st[ns++]= {u.a, t.lvl - 1, t.mult * u.b};
  }
 }
 int n_= 0;
 int root_= 0;
};
