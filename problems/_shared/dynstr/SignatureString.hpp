#pragma once
// 署名の DAG で表した永続の文字列 SignatureString。静的な構築に加えて、連結と分割を持つ。
// 口は NeoLibrary の PersistentString に寄せてある (substr、insert、erase、両端の追加と削除、truncate)。
// 研究用の試作で、NeoLibrary には採らない (2026-12-12 に本人が決めた)。
// 経緯と測った値は algo-notes の notes/string-library-design.md の「段 A の結果」から「速さを詰めた回の結果」までにある。
//
// 作り (試作 neo-dynstr3):
// - 文字 0〜255 は署名 1〜256 へ固定する。それ以外の署名は、run (子, 回数) と塊 (子の列) から作る。
// - 各段で、同じ署名の連続を run にまとめ、前後 R 個の中の優先度が最小の所で塊に切り、塊を 1 個の節にする。
//   節は子をいくつでも持てる (K の上限は決めない)。段の数だけ高さが増える (対に畳まない)。
// - 優先度は中身の多項式ハッシュ (法 2^61-1) から作る。種は実行ごとの乱数で、答えには依らない。
// - DYNASTR_HASH を定義しない版 (辞書の版) は、run と塊を辞書で引いて同じ中身を共有する。答えは厳密。
//   DYNASTR_HASH を定義した版 (ハッシュの版) は辞書を引かず、署名の一致をハッシュで決める。長さ / 2^61 ほどで誤る。
// - 位置 i と j の LCP と大小は、根から i と j まで降りた残りの列を比べて求める。同じ中身は段が違っても飛ばせる。
// - 署名の置き場はプロセスで 1 つ。別の SignatureString どうしも比べられる。
//
// 連結と分割 (継ぎ目だけを作り直す):
// - 各署名は、その中身を組み立てた段 (step) を持つ。step は中身だけで決まる。
// - 段 l の層 X_l は、文字から l 段畳んだ列で、step が l 以下の署名を 1 個の記号として持つ。
// - 根から位置 p までの左 (右) の列を 1 回の降下でカーソルに取り、段ごとに要る記号を O(1) 償却で取り出す。
// - 連結 a + b は、a の右端と b の左端の周りの窓だけを、段 0 から順に build_root と同じ規則で畳み直す。
//   窓の両端は、外側と内側の前後 R 個を見て塊の境目になるまで広げる。
// - 1 回の連結と分割で作る署名は O(段数 + 窓)。古い版の署名は書き換えないので、版は根の番号だけで写せる。
// - 使わなくなった署名を詰める gc はまだ作っていない。
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#ifndef DYNASTR_RADIUS
#define DYNASTR_RADIUS 2
#endif
// 窓の端を、継ぎ目から何個ぶん外側まで広げるか。
#ifndef DYNASTR_MARGIN
#define DYNASTR_MARGIN (DYNASTR_RADIUS + 2)
#endif
static_assert(DYNASTR_RADIUS >= 1 && DYNASTR_RADIUS <= 7, "R は 1 以上 7 以下");

namespace dynstr_internal {
using u64= std::uint64_t;

// 試作の測定用。窓の不変条件が崩れて一から組み直した回数。
inline long long fallback_count= 0;
inline long long stall_count= 0;

// ──── 優先度の種とハッシュ ────
inline constexpr u64 MOD61= (u64(1) << 61) - 1;

inline u64 mix64(u64 z) {
 z+= 0x9E3779B97F4A7C15ull;
 z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
 z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
 return z ^ (z >> 31);
}

#ifdef DYNASTR_PRIORITY_SALT
inline u64 priority_salt_value() { return u64(DYNASTR_PRIORITY_SALT); }
#else
inline u64 priority_salt_value() {
 static const u64 v= [] {
  u64 x= u64(std::chrono::steady_clock::now().time_since_epoch().count());
  x^= u64(reinterpret_cast<std::uintptr_t>(&x)) >> 4;
  return mix64(x);
 }();
 return v;
}
#endif

// 多項式ハッシュの基数 (実行ごとの乱数) と、基数の累乗。
#ifdef DYNASTR_HASH_BASE
inline u64 hash_base_value() { return u64(DYNASTR_HASH_BASE); }
#else
inline u64 hash_base_value() {
 static const u64 v= [] {
  u64 x= u64(std::chrono::steady_clock::now().time_since_epoch().count()) ^ 0x243F6A8885A308D3ull;
  x= mix64(x) % MOD61;
  return x < 1024 ? x + 1024 : x;
 }();
 return v;
}
#endif
inline u64 add61(u64 a, u64 b) {
 const u64 s= a + b;
 return s >= MOD61 ? s - MOD61 : s;
}
inline u64 mul61(u64 a, u64 b) {
 const __uint128_t z= __uint128_t(a) * b;
 u64 lo= u64(z & MOD61), hi= u64(z >> 61);
 lo+= hi;
 return lo >= MOD61 ? lo - MOD61 : lo;
}
inline std::vector<u64> &pow_table() {
 static std::vector<u64> t{1};
 return t;
}
inline u64 powb(long long k) {
 std::vector<u64> &t= pow_table();
 if(k < 0) return 0;
 const u64 b= hash_base_value();
 while((long long)t.size() <= k) t.push_back(mul61(t.back(), b));
 return t[std::size_t(k)];
}
// 1 + B^L + ... + B^(L*(m-1))。run のハッシュに使う。
inline u64 geom_run(int L, int m) {
 if(m <= 0) return 0;
 if(m == 1) return 1;
 const int h= m / 2;
 const u64 g= geom_run(L, h);
 const u64 xh= powb((long long)L * h);
 u64 r= mul61(g, add61(1, xh));
 if(m & 1) r= add61(r, powb((long long)L * (m - 1)));
 return r;
}

// ──── 署名の節 ────
// type は 0 が文字、1 が run、2 が塊。
//   type 0: a に文字の値 (0〜255)。len は 1、height は 0、step は 0。
//   type 1: a は子の署名、cnt は繰り返しの回数。展開は val(a) を cnt 回。
//   type 2: a は kids の先頭の番号、cnt は子の数。展開は子を左から並べたもの。
// h は中身の多項式ハッシュ、first は先頭の文字、height は展開の木の高さ、step は作られた段。
struct Node {
 u64 h;
#ifdef DYNASTR_REV_HASH
 u64 rh;
#endif
 int len;
 int a;
 int cnt;
 int height;
 int step;
 unsigned char type;
 unsigned char first;
};

// 試作の測定用の内訳。
#ifdef DYNASTR_PROF
namespace prof {
inline long long ns_fold= 0, ns_extend= 0, ns_concat= 0, ns_split= 0, ns_lcp= 0, ns_build= 0;
inline long long make_run_calls= 0, make_block_calls= 0, new_nodes= 0, intern_probes= 0;
inline long long fold_calls= 0, fold_tokens= 0, fold_blocks= 0, layer_calls= 0, extend_iters= 0;
inline long long window_tokens= 0, ns_cursor= 0, ns_boundary= 0, cursor_calls= 0, cursor_pushes= 0, takes= 0, peeks= 0;
inline long long cmp_calls=0, expand_calls=0, descend_calls=0, skip_steps=0;
struct Timer {
 long long &acc;
#ifdef DYNASTR_PROF_NOTIME
 explicit Timer(long long &a): acc(a) {}
#else
 std::chrono::steady_clock::time_point t0= std::chrono::steady_clock::now();
 explicit Timer(long long &a): acc(a) {}
 ~Timer() {
  acc+= std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count();
 }
#endif
};
inline void reset() {
 ns_fold= ns_extend= ns_concat= ns_split= ns_lcp= ns_build= 0;
 make_run_calls= make_block_calls= new_nodes= intern_probes= 0;
 fold_calls= fold_tokens= fold_blocks= layer_calls= extend_iters= window_tokens= 0;
 ns_cursor= ns_boundary= 0; cursor_calls= cursor_pushes= takes= 0; peeks= 0;
 cmp_calls= expand_calls= descend_calls= skip_steps= 0;
}
}  // namespace prof
#define DPROF(x) x
#else
#define DPROF(x)
#endif

// 署名の置き場と、run と塊の辞書 (辞書の版だけ)。開番地法で、鍵がぶつかった候補は子を比べて確かめる。
struct SignatureTable {
 std::vector<Node> node;
 std::vector<std::uint32_t> prio;  // 各署名の優先度の上 32 ビット
 std::vector<int> kids;
 std::vector<int> kid_pref;  // 塊の子の、そこまでの長さの和 (kids と同じ添字)
#ifndef DYNASTR_HASH
 std::vector<int> run_slot, blk_slot;
 int run_used= 0, blk_used= 0;
#endif
 // 試作の測定用。直近の組み立ての段数。
 int levels= 0;
 // 1 つの塊の子の数の最大。静的な問い合わせのスタックの見積もりに使う。
 int max_cnt= 4;

 SignatureTable() {
  node.reserve(1 << 17);
  prio.reserve(1 << 17);
  kids.reserve(1 << 17);
  kid_pref.reserve(1 << 17);
  node.push_back({0, 0, 0, 0, -1, 0, 0, 0});
  prio.push_back(0);
  for(int c= 0; c < 256; ++c) {
   node.push_back({u64(c) + 1, 1, c, 1, 0, 0, 0, (unsigned char)c});
   prio.push_back(std::uint32_t(mix64(u64(c) + 1 + priority_salt_value()) >> 32));
  }
#ifndef DYNASTR_HASH
  run_slot.assign(1 << 10, 0);
  blk_slot.assign(1 << 10, 0);
#endif
 }

 int new_node(int type, int a, int cnt, u64 h,
#ifdef DYNASTR_REV_HASH
              u64 rh,
#endif
              int len, int height, int step, int first) {
  DPROF(++prof::new_nodes;)
  node.push_back({h,
#ifdef DYNASTR_REV_HASH
                  rh,
#endif
                  len, a, cnt, height, step, (unsigned char)type, (unsigned char)first});
  prio.push_back(std::uint32_t(mix64(h + priority_salt_value()) >> 32));
  return int(node.size()) - 1;
 }

 std::uint32_t priority_of(int s) const { return prio[s]; }
 // run (s を m 回) の (優先度, ハッシュ)。署名を作らずに比べるために使う。
 std::pair<std::uint32_t, u64> run_prio(int s, int m) const {
  if(m == 1) return {prio[s], node[s].h};
  const u64 h= mul61(node[s].h, geom_run(node[s].len, m));
  return {std::uint32_t(mix64(h + priority_salt_value()) >> 32), h};
 }

 bool less_prio(int x, int y) const {
  if(prio[x] != prio[y]) return prio[x] < prio[y];
  return node[x].h < node[y].h;
 }
 template <class P>
 static bool less_pair(P a, P b) {
  return a.first != b.first ? a.first < b.first : a.second < b.second;
 }
 // 同点を許す比較 (a <= b)。
 template <class P>
 static bool le_pair(P a, P b) {
  return !less_pair(b, a);
 }

 int make_run(int s, int m, int step) {
  DPROF(++prof::make_run_calls;)
  const int L= node[s].len;
  const long long len= (long long)L * m;
  const u64 h= mul61(node[s].h, geom_run(L, m));
#ifdef DYNASTR_REV_HASH
  const u64 rh= mul61(node[s].rh, geom_run(L, m));
#endif
#ifndef DYNASTR_HASH
  std::vector<int> &slot= run_slot;
  int &used= run_used;
  const int mask= int(slot.size()) - 1;
  int i= int(mix64((u64(unsigned(s)) << 32) | unsigned(m))) & mask;
  for(;;) {
   DPROF(++prof::intern_probes;)
   const int id= slot[i];
   if(id == 0) break;
   if(node[id].type == 1 && node[id].a == s && node[id].cnt == m) return id;
   i= (i + 1) & mask;
  }
  const int id= new_node(1, s, m, h,
#ifdef DYNASTR_REV_HASH
                         rh,
#endif
                         int(len), node[s].height + 1, step, node[s].first);
  slot[i]= id;
  if(++used * 2 > int(slot.size())) {
   std::vector<int> old;
   old.swap(slot);
   slot.assign(old.size() * 2, 0);
   const int nm= int(slot.size()) - 1;
   for(int x: old)
    if(x) {
     int j= int(mix64((u64(unsigned(node[x].a)) << 32) | unsigned(node[x].cnt))) & nm;
     while(slot[j]) j= (j + 1) & nm;
     slot[j]= x;
    }
  }
  return id;
#else
  return new_node(1, s, m, h,
#ifdef DYNASTR_REV_HASH
                  rh,
#endif
                  int(len), node[s].height + 1, step, int(node[s].first));
#endif
 }

 // 塊の署名。ch は子の署名の列 (cnt 個)。
 int make_block(const int *ch, int cnt, int level, int total_len, int max_h) {
  DPROF(++prof::make_block_calls;)
  if(cnt > max_cnt) max_cnt= cnt;
  u64 h= 0;
  long long pref= 0;
  for(int i= 0; i < cnt; ++i) {
   h= add61(h, mul61(node[ch[i]].h, powb(pref)));
   pref+= node[ch[i]].len;
  }
#ifdef DYNASTR_REV_HASH
  u64 rh= 0;
  long long suf= 0;
  for(int i= cnt - 1; i >= 0; --i) {
   rh= add61(rh, mul61(node[ch[i]].rh, powb(suf)));
   suf+= node[ch[i]].len;
  }
#endif
#ifndef DYNASTR_HASH
  std::vector<int> &slot= blk_slot;
  int &used= blk_used;
  const int mask= int(slot.size()) - 1;
  int i= int(h) & mask;
  for(;;) {
   DPROF(++prof::intern_probes;)
   const int id= slot[i];
   if(id == 0) break;
   if(node[id].type == 2 && node[id].cnt == cnt) {
    const int *p= &kids[node[id].a];
    int q= 0;
    while(q < cnt && p[q] == ch[q]) ++q;
    if(q == cnt) return id;
   }
   i= (i + 1) & mask;
  }
  const int off= int(kids.size());
  kids.insert(kids.end(), ch, ch + cnt);
  {
   int pref= 0;
   for(int i= 0; i < cnt; ++i) {
    pref+= node[ch[i]].len;
    kid_pref.push_back(pref);
   }
  }
  const int id= new_node(2, off, cnt, h,
#ifdef DYNASTR_REV_HASH
                         rh,
#endif
                         total_len, max_h + 1, level, int(node[ch[0]].first));
  slot[i]= id;
  if(++used * 2 > int(slot.size())) {
   std::vector<int> old;
   old.swap(slot);
   slot.assign(old.size() * 2, 0);
   const int nm= int(slot.size()) - 1;
   for(int x: old)
    if(x) {
     int j= int(node[x].h) & nm;
     while(slot[j]) j= (j + 1) & nm;
     slot[j]= x;
    }
  }
  return id;
#else
  const int off= int(kids.size());
  kids.insert(kids.end(), ch, ch + cnt);
  return new_node(2, off, cnt, h,
#ifdef DYNASTR_REV_HASH
                  rh,
#endif
                  total_len, max_h + 1, level, int(node[ch[0]].first));
#endif
 }
};

inline SignatureTable &sig_table() {
 static SignatureTable table;
 return table;
}

// 記号と、その繰り返しの回数。RLE の 1 個。
struct Tok {
 int s;
 int m;
};

struct Seg {
 int s;
 int m;
};

// 試作の測定用の作業領域。呼び出しをまたいで使い回す。
struct Scratch {
 std::vector<Tok> win, win2;
 std::vector<int> toks;
 std::vector<u64> pri;
 std::vector<std::pair<std::uint32_t, u64>> ph;
 std::vector<char> bound;
 std::vector<Seg> cl, cr;
 Scratch() {
  win.reserve(512);
  win2.reserve(512);
  toks.reserve(512);
  pri.reserve(512);
  ph.reserve(512);
  bound.reserve(512);
  cl.reserve(1024);
  cr.reserve(1024);
 }
};
inline Scratch &scratch() {
 static Scratch s;
 return s;
}

inline bool same_sig(int a, int b) {
#ifdef DYNASTR_HASH
 const SignatureTable &tb= sig_table();
 return a == b || (tb.node[a].h == tb.node[b].h && tb.node[a].len == tb.node[b].len);
#else
 return a == b;
#endif
}

inline void tok_push_back(std::vector<Tok> &v, Tok p) {
 if(p.m <= 0) return;
 if(!v.empty() && same_sig(v.back().s, p.s)) v.back().m+= p.m;
 else v.push_back(p);
}
inline void tok_push_front(std::vector<Tok> &v, Tok p) {
 if(p.m <= 0) return;
 if(!v.empty() && same_sig(v.front().s, p.s)) v.front().m+= p.m;
 else v.insert(v.begin(), p);
}

// RLE の 1 個 (m 個の同じ署名) を、段 level の署名にする。m が 1 なら元の署名。
inline int rle_sig(int s, int m, int level) { return m == 1 ? s : sig_table().make_run(s, m, level); }

// ──── カーソル ────
// 根の右端 (左端) から段ごとの記号を 1 個ずつ取り出す。1 回の降下で作る。
// st の上ほど、継ぎ目に近い記号。
struct Cursor {
 std::vector<Seg> *st;
 int right;
 int cov;
};

inline void cursor_descend_left(const std::vector<Node> &nd, const std::vector<int> &kids, int s, int pos,
                                std::vector<Seg> &st) {
 DPROF(++prof::cursor_pushes;)
 if(pos <= 0) return;
 const Node &u= nd[s];
 if(pos >= u.len || u.type == 0) {
  st.push_back({s, 1});
  return;
 }
 if(u.type == 1) {
  const int w= nd[u.a].len;
  const int t= pos / w, r= pos % w;
  if(t > 0) st.push_back({u.a, t});
  if(r > 0) cursor_descend_left(nd, kids, u.a, r, st);
  return;
 }
 const int *pf= &sig_table().kid_pref[u.a];
 int j= 0;
 while(pos >= pf[j]) ++j;
 const int acc= j == 0 ? 0 : pf[j - 1];
 for(int i= 0; i < j; ++i) st.push_back({kids[u.a + i], 1});
 if(pos - acc > 0) cursor_descend_left(nd, kids, kids[u.a + j], pos - acc, st);
}

inline void cursor_descend_right(const std::vector<Node> &nd, const std::vector<int> &kids, int s, int pos,
                                 std::vector<Seg> &st) {
 DPROF(++prof::cursor_pushes;)
 const Node &u= nd[s];
 if(pos >= u.len) return;
 if(pos <= 0 || u.type == 0) {
  st.push_back({s, 1});
  return;
 }
 if(u.type == 1) {
  const int w= nd[u.a].len;
  const int t= pos / w, r= pos % w;
  if(r > 0) {
   const int full= u.cnt - t - 1;
   if(full > 0) st.push_back({u.a, full});
   cursor_descend_right(nd, kids, u.a, r, st);
  } else {
   const int full= u.cnt - t;
   if(full > 0) st.push_back({u.a, full});
  }
  return;
 }
 const int *pf= &sig_table().kid_pref[u.a];
 int j= 0;
 while(pos >= pf[j]) ++j;
 const int acc= j == 0 ? 0 : pf[j - 1];
 for(int i= u.cnt - 1; i > j; --i) st.push_back({kids[u.a + i], 1});
 cursor_descend_right(nd, kids, kids[u.a + j], pos - acc, st);
}

inline void cursor_build_left(int root, int pos, Cursor &c) {
 DPROF(prof::Timer _t(prof::ns_cursor); ++prof::cursor_calls;)
 SignatureTable &tb= sig_table();
 c.st= &scratch().cl;
 c.st->clear();
 c.right= 0;
 c.cov= 0;
 cursor_descend_left(tb.node, tb.kids, root, pos, *c.st);
}
inline void cursor_build_right(int root, int pos, Cursor &c) {
 DPROF(prof::Timer _t(prof::ns_cursor); ++prof::cursor_calls;)
 SignatureTable &tb= sig_table();
 c.st= &scratch().cr;
 c.st->clear();
 c.right= 1;
 c.cov= 0;
 cursor_descend_right(tb.node, tb.kids, root, pos, *c.st);
}

// スタックの上を、段 level の記号になるまで開く。
inline void cursor_open(Cursor &c, int level) {
 SignatureTable &tb= sig_table();
 const std::vector<Node> &nd= tb.node;
 const std::vector<int> &kids= tb.kids;
 std::vector<Seg> &st= *c.st;
 while(!st.empty()) {
  const Seg t= st.back();
  const Node &u= nd[t.s];
  if(u.step <= level) return;
  st.pop_back();
  if(u.type == 1) {
   st.push_back({u.a, t.m * u.cnt});
   continue;
  }
  if(t.m > 1) st.push_back({t.s, t.m - 1});
  if(c.right) {
   for(int i= u.cnt - 1; i >= 0; --i) st.push_back({kids[u.a + i], 1});
  } else {
   for(int i= 0; i < u.cnt; ++i) st.push_back({kids[u.a + i], 1});
  }
 }
}

// カーソルから段 level の記号を 1 個 (続く同じ署名をまとめた run) 取る。
inline bool cursor_take(Cursor &c, int level, Tok &out) {
 if(c.st->empty()) return false;
 cursor_open(c, level);
 if(c.st->empty()) return false;
 Seg t= c.st->back();
 c.st->pop_back();
 int s= t.s, m= t.m;
 for(;;) {
  cursor_open(c, level);
  if(c.st->empty()) break;
  if(!same_sig(c.st->back().s, s)) break;
  m+= c.st->back().m;
  c.st->pop_back();
 }
 out= {s, m};
 return true;
}

// カーソルの先頭の k 個を、消費せずに読む (out は近い順)。
inline int cursor_peek(Cursor &c, int level, int k, Tok *out) {
 DPROF(++prof::peeks;)
 int got= 0;
 while(got < k) {
  if(c.st->empty()) break;
  cursor_open(c, level);
  if(c.st->empty()) break;
  Seg t= c.st->back();
  c.st->pop_back();
  int s= t.s, m= t.m;
  for(;;) {
   cursor_open(c, level);
   if(c.st->empty()) break;
   if(!same_sig(c.st->back().s, s)) break;
   m+= c.st->back().m;
   c.st->pop_back();
  }
  out[got++]= {s, m};
 }
 for(int i= got - 1; i >= 0; --i) c.st->push_back({out[i].s, out[i].m});
 return got;
}

// 段 level の位置 pos が記号の境目か。0 と末尾も真。
inline bool layer_boundary(int s, int level, int pos) {
 DPROF(++prof::layer_calls; prof::Timer _bt(prof::ns_boundary);)
 const SignatureTable &tb= sig_table();
 const std::vector<Node> &nd= tb.node;
 if(pos <= 0 || pos >= nd[s].len) return true;
 const int *kids= tb.kids.data();
 for(;;) {
  const Node &u= nd[s];
  if(level >= u.step) return false;
  if(u.type == 1) {
   const int w= nd[u.a].len;
   if(pos % w == 0) return true;
   pos%= w;
   s= u.a;
   continue;
  }
  const int *pf= &tb.kid_pref[u.a];
  int j= 0;
  while(j < u.cnt) {
   const int acc= j == 0 ? 0 : pf[j - 1];
   if(pos == acc) return true;
   if(pos < pf[j]) {
    pos-= acc;
    s= kids[u.a + j];
    break;
   }
   ++j;
  }
 }
}

// ──── 組み立て ────
// 窓 (段 level の RLE の列) を 1 段畳む。窓の両端は塊の境目であること。
// ctxr は窓の右の外側の記号 (ncr 個)。右端の境目の確認に使った記号で、窓の中の境界の判定に要る。
inline void fold_window(const std::vector<Tok> &w, int level, const Tok *ctxr, int ncr, bool whole, std::vector<Tok> &out) {
 DPROF(prof::Timer _t(prof::ns_fold); ++prof::fold_calls; prof::fold_tokens+= (long long)w.size(); prof::window_tokens+= (long long)w.size();)
 SignatureTable &tb= sig_table();
 Scratch &sc= scratch();
 const int k= int(w.size());
 constexpr int R= DYNASTR_RADIUS;
 sc.toks.resize(k);
 sc.ph.clear();
 for(int i= 0; i < k; ++i) {
  sc.toks[i]= rle_sig(w[i].s, w[i].m, level + 1);
  sc.ph.push_back({tb.priority_of(sc.toks[i]), tb.node[sc.toks[i]].h});
 }
 const std::vector<std::pair<std::uint32_t, u64>> &ph= sc.ph;
 // 右の外側の優先度。窓の右端から R 個の判定にだけ要る。
 std::pair<std::uint32_t, u64> cr[8];
 const int ncr_use= std::min(ncr, R);
 for(int i= 0; i < ncr_use; ++i) cr[i]= tb.run_prio(ctxr[i].s, ctxr[i].m);
 sc.bound.assign(k, 0);
 sc.bound[0]= 1;
 for(int i= 1; i < k; ++i) {
  const std::pair<std::uint32_t, u64> pi= ph[i];
  // すぐ左だけ厳密に小さく、ほかの前後 R 個は同点でもよい (周期のある列でも切れるように)。
  bool ok= SignatureTable::less_pair(pi, ph[i - 1]);
  for(int d= -R; d <= -2 && ok; ++d) {
   const int j= i + d;
   if(j < 0) continue;
   if(!SignatureTable::le_pair(pi, ph[j])) ok= false;
  }
  for(int d= 1; d <= R && ok; ++d) {
   const int j= i + d;
   if(j < k) {
    if(!SignatureTable::le_pair(pi, ph[j])) ok= false;
   } else if(j - k < ncr_use) {
    if(!SignatureTable::le_pair(pi, cr[j - k])) ok= false;
   }
  }
  sc.bound[i]= ok;
 }
 // 文字列全体が 2 個のときは、規則に依らず 1 個の塊にする (そうしないと段が止まる)。
 if(whole && k == 2) sc.bound[1]= 0;
 out.clear();
 int i= 0;
 for(;;) {
  int j= i + 1;
  while(j < k && !sc.bound[j]) ++j;
  DPROF(++prof::fold_blocks;)
  if(j - i == 1) {
   tok_push_back(out, {sc.toks[i], 1});
  } else {
   int max_h= 0, total_len= 0;
   for(int q= i; q < j; ++q) {
    max_h= std::max(max_h, tb.node[sc.toks[q]].height);
    total_len+= tb.node[sc.toks[q]].len;
   }
   const int id= tb.make_block(&sc.toks[i], j - i, level + 1, total_len, max_h);
   tok_push_back(out, {id, 1});
  }
  if(j >= k) break;
  i= j;
 }
}

// 文字列から根の署名を作る。
inline int build_root(std::string_view s) {
 DPROF(prof::Timer _t(prof::ns_build);)
 SignatureTable &tb= sig_table();
 const int n= int(s.size());
 tb.levels= 0;
 if(n == 0) return 0;
 Scratch &sc= scratch();
 std::vector<Tok> *cur= &sc.win, *nxt= &sc.win2;
 cur->clear();
 for(int i= 0; i < n;) {
  int j= i + 1;
  while(j < n && s[j] == s[i]) ++j;
  cur->push_back({1 + (unsigned char)s[i], j - i});
  i= j;
 }
 int level= 0;
 for(;;) {
  fold_window(*cur, level, nullptr, 0, true, *nxt);
  ++tb.levels;
  ++level;
  std::swap(cur, nxt);
  if(cur->size() == 1 && (*cur)[0].m == 1) return (*cur)[0].s;
 }
}

// ──── 静的な問い合わせ ────
// 展開の列の 1 個。署名 s の展開を mult 回並べたものを、段 lvl の記号として持つ。
struct Seg2 {
 int s;
 int lvl;
 int mult;
};

// スタックの上 (左端) の 1 個を開く。
inline void expand_top(const std::vector<Node> &nd, const std::vector<int> &kids, Seg2 *st, int &n) {
 DPROF(++prof::expand_calls;)
 const Seg2 t= st[--n];
 const Node &u= nd[t.s];
 if(t.lvl > u.height) {
  st[n++]= {t.s, u.height, t.mult};
  return;
 }
 if(u.type == 0) {
  st[n++]= t;
  return;
 }
 if(u.type == 1) {
  st[n++]= {u.a, t.lvl - 1, t.mult * u.cnt};
  return;
 }
 if(t.mult > 1) st[n++]= {t.s, t.lvl, t.mult - 1};
 for(int i= u.cnt - 1; i >= 0; --i) st[n++]= {kids[u.a + i], t.lvl - 1, 1};
}

inline int stack_need(int h1, int h2) {
 const int h= std::max(h1, h2) + 2;
 return h * (sig_table().max_cnt + 2) + 64;
}

// 位置 pos までの降下。node の展開の pos 以降を左から右の順に out に積み、pos の文字を first に入れる。
inline void descend(const std::vector<Node> &nd, const std::vector<int> &kids, int node, int lvl, int pos, Seg2 *out,
                    int &cnt, unsigned char &first) {
 DPROF(++prof::descend_calls;)
 if(pos <= 0) {
  out[cnt++]= {node, lvl, 1};
  first= nd[node].first;
  return;
 }
 const Node &u= nd[node];
 if(lvl > u.height) lvl= u.height;
 if(pos >= u.len) {
  // 空の残り (呼ばれないはず)。
  out[cnt++]= {node, lvl, 1};
  first= nd[node].first;
  return;
 }
 if(u.type == 1) {
  const int w= nd[u.a].len;
  const int t= pos / w, r= pos % w;
  if(r == 0) {
   out[cnt++]= {u.a, lvl - 1, u.cnt - t};
   first= nd[u.a].first;
   return;
  }
  descend(nd, kids, u.a, lvl - 1, r, out, cnt, first);
  if(u.cnt - t - 1 > 0) out[cnt++]= {u.a, lvl - 1, u.cnt - t - 1};
  return;
 }
 if(u.type == 2) {
  const int *pf= &sig_table().kid_pref[u.a];
  int j= 0;
  while(pos >= pf[j]) ++j;
  const int acc= j == 0 ? 0 : pf[j - 1];
  descend(nd, kids, kids[u.a + j], lvl - 1, pos - acc, out, cnt, first);
  for(int i = j + 1; i < u.cnt; ++i) out[cnt++]= {kids[u.a + i], lvl - 1, 1};
  return;
 }
 first= (unsigned char)u.a;
}

// [pos1, pos1 + lim) と [pos2, pos2 + lim) の LCP。返り値は lim 以下。
inline int lcp_core(const std::vector<Node> &nd, const std::vector<int> &kids, int root1, int pos1, int root2, int pos2,
                    int lim, Seg2 *x, Seg2 *y) {
 DPROF(prof::Timer _t(prof::ns_lcp);)
 int nx= 0, ny= 0;
 unsigned char f1= 0, f2= 0;
 descend(nd, kids, root1, nd[root1].height, pos1, x, nx, f1);
 descend(nd, kids, root2, nd[root2].height, pos2, y, ny, f2);
 std::reverse(x, x + nx);
 std::reverse(y, y + ny);
 if(f1 != f2) return 0;
 int matched= 0;
 for(;;) {
  if(!nx || !ny) break;
  if(same_sig(x[nx - 1].s, y[ny - 1].s)) {
   Seg2 &a= x[nx - 1];
   Seg2 &b= y[ny - 1];
   const int t= std::min(a.mult, b.mult);
   matched+= t * nd[a.s].len;
   if(matched >= lim) return lim;
   a.mult-= t;
   b.mult-= t;
   if(!a.mult) --nx;
   if(!b.mult) --ny;
   continue;
  }
  if(x[nx - 1].lvl > y[ny - 1].lvl) {
   expand_top(nd, kids, x, nx);
   continue;
  }
  if(y[ny - 1].lvl > x[nx - 1].lvl) {
   expand_top(nd, kids, y, ny);
   continue;
  }
  const Seg2 &a= x[nx - 1];
  const Seg2 &b= y[ny - 1];
  if(nd[a.s].first != nd[b.s].first) return matched;
  expand_top(nd, kids, x, nx);
  expand_top(nd, kids, y, ny);
 }
 return matched;
}

// [pos1, pos1 + l1) と [pos2, pos2 + l2) の大小。前が小さければ -1、等しければ 0、大きければ 1。
inline int compare_core(const std::vector<Node> &nd, const std::vector<int> &kids, int root1, int pos1, int l1, int root2,
                        int pos2, int l2, Seg2 *x, Seg2 *y) {
 DPROF(prof::Timer _t(prof::ns_lcp); ++prof::cmp_calls;)
 const int m= std::min(l1, l2);
 if(m == 0) return (l1 > l2) - (l1 < l2);
 int nx= 0, ny= 0;
 unsigned char f1= 0, f2= 0;
 descend(nd, kids, root1, nd[root1].height, pos1, x, nx, f1);
 descend(nd, kids, root2, nd[root2].height, pos2, y, ny, f2);
 std::reverse(x, x + nx);
 std::reverse(y, y + ny);
 if(f1 != f2) return f1 < f2 ? -1 : 1;
 int matched= 0;
 for(;;) {
  if(!nx || !ny) break;
  if(same_sig(x[nx - 1].s, y[ny - 1].s)) {
   Seg2 &a= x[nx - 1];
   Seg2 &b= y[ny - 1];
   const int t= std::min(a.mult, b.mult);
   matched+= t * nd[a.s].len;
   if(matched >= m) return (l1 > l2) - (l1 < l2);
   a.mult-= t;
   b.mult-= t;
   if(!a.mult) --nx;
   if(!b.mult) --ny;
   continue;
  }
  if(x[nx - 1].lvl > y[ny - 1].lvl) {
   expand_top(nd, kids, x, nx);
   continue;
  }
  if(y[ny - 1].lvl > x[nx - 1].lvl) {
   expand_top(nd, kids, y, ny);
   continue;
  }
  const Seg2 &a= x[nx - 1];
  const Seg2 &b= y[ny - 1];
  const unsigned char fa= nd[a.s].first, fb= nd[b.s].first;
  if(fa != fb) return fa < fb ? -1 : 1;
  expand_top(nd, kids, x, nx);
  expand_top(nd, kids, y, ny);
 }
 return nx == 0 ? (ny == 0 ? 0 : -1) : 1;
}

inline constexpr int STACK_CAP= 1024;

inline int lcp_range(int root1, int pos1, int root2, int pos2, int lim) {
 if(lim <= 0) return 0;
 const SignatureTable &tb= sig_table();
 const int need= stack_need(tb.node[root1].height, tb.node[root2].height);
 if(need <= STACK_CAP) {
  Seg2 x[STACK_CAP], y[STACK_CAP];
  return lcp_core(tb.node, tb.kids, root1, pos1, root2, pos2, lim, x, y);
 }
 std::vector<Seg2> x(need), y(need);
 return lcp_core(tb.node, tb.kids, root1, pos1, root2, pos2, lim, x.data(), y.data());
}

inline int compare_range(int root1, int pos1, int l1, int root2, int pos2, int l2) {
 const int m= std::min(l1, l2);
 if(m == 0) return (l1 > l2) - (l1 < l2);
 const SignatureTable &tb= sig_table();
 const int need= stack_need(tb.node[root1].height, tb.node[root2].height);
 if(need <= STACK_CAP) {
  Seg2 x[STACK_CAP], y[STACK_CAP];
  return compare_core(tb.node, tb.kids, root1, pos1, l1, root2, pos2, l2, x, y);
 }
 std::vector<Seg2> x(need), y(need);
 return compare_core(tb.node, tb.kids, root1, pos1, l1, root2, pos2, l2, x.data(), y.data());
}

// ──── 連結と分割 ────
// 片側の外の記号を、カーソルから先に取っておく置き場。近い順。
struct Pending {
 Tok tk[8];
 std::pair<std::uint32_t, u64> pr[8];
 int n= 0;
 int fetched= 0;  // この段で窓に足した記号の数
 bool done= false;
};

inline bool pending_fill(Cursor &c, int level, Pending &p, int cap) {
 if(p.n >= cap) return true;
 Tok t;
 if(!cursor_take(c, level, t)) return false;
 p.tk[p.n]= t;
 p.pr[p.n]= sig_table().run_prio(t.s, t.m);
 ++p.n;
 return true;
}

// 窓の左端が塊の始まりになるまで、a の層から記号を足す。
inline void extend_left_win(std::vector<Tok> &w, Cursor &cl, Pending &pl, int ra, int lenA, int &covA, int level) {
 DPROF(prof::Timer _t(prof::ns_extend);)
 SignatureTable &tb= sig_table();
 constexpr int R= DYNASTR_RADIUS;
 // 継ぎ目から遠い側は、この段で R+1 個以上の記号を取ったうえで、端が塊の境目になるまで広げる。
 // 次の段の切り方は R 個ぶん先まで効くので、境目を R+1 個ぶん外側に置く。
 if(pl.done) return;
 while(covA < lenA) {
  DPROF(++prof::extend_iters;)
  while(pl.n < R) {
   if(!pending_fill(cl, level, pl, R)) break;
  }
  if(pl.fetched >= DYNASTR_MARGIN && pl.n == R && int(w.size()) >= R + 1) {
   const int pos= lenA - covA;
   const std::pair<std::uint32_t, u64> p0= tb.run_prio(w[0].s, w[0].m);
   bool ok= SignatureTable::less_pair(p0, pl.pr[0]);
   for(int i= 1; i < R && ok; ++i)
    if(!SignatureTable::le_pair(p0, pl.pr[i])) ok= false;
   for(int i= 1; i <= R && i < int(w.size()) && ok; ++i)
    if(!SignatureTable::le_pair(p0, tb.run_prio(w[i].s, w[i].m))) ok= false;
   if(ok && layer_boundary(ra, level + 1, pos)) {
    pl.done= true;
    return;
   }
  }
  if(pl.n == 0) return;  // 文字列の先頭まで来た
  ++pl.fetched;
  tok_push_front(w, pl.tk[0]);
  covA+= tb.node[pl.tk[0].s].len * pl.tk[0].m;
  for(int i= 1; i < pl.n; ++i) pl.tk[i - 1]= pl.tk[i], pl.pr[i - 1]= pl.pr[i];
  --pl.n;
 }
}

// 窓の右端が塊の終わりになるまで、b の層から記号を足す。最後に右の外の記号を ctx に残す。
// pos_off は、rb の中での窓の右端の位置のずれ (分割の右の半分は k 文字右にある)。
inline void extend_right_win(std::vector<Tok> &w, Cursor &cr, Pending &pr, int rb, int lenB, int &covB, int pos_off,
                             int level, Tok *ctx, int &nctx_out) {
 DPROF(prof::Timer _t(prof::ns_extend);)
 SignatureTable &tb= sig_table();
 constexpr int R= DYNASTR_RADIUS;
 if(pr.done) return;  // 右の外の記号は、確認したときのまま残す (fold が使う)
 while(covB < lenB) {
  DPROF(++prof::extend_iters;)
  while(pr.n < R + 1) {
   if(!pending_fill(cr, level, pr, R + 1)) break;
  }
  if(pr.fetched >= DYNASTR_MARGIN && pr.n >= R + 1 && int(w.size()) >= R) {
   const int pos= covB;
   bool ok= SignatureTable::less_pair(pr.pr[0], tb.run_prio(w[w.size() - 1].s, w[w.size() - 1].m));
   for(int i= 1; i <= R && ok; ++i)
    if(!SignatureTable::le_pair(pr.pr[0], pr.pr[i])) ok= false;
   for(int i= 2; i <= R && i <= int(w.size()) && ok; ++i)
    if(!SignatureTable::le_pair(pr.pr[0], tb.run_prio(w[w.size() - i].s, w[w.size() - i].m))) ok= false;
   if(ok && layer_boundary(rb, level + 1, pos_off + pos)) {
    pr.done= true;
    nctx_out= std::min(R, pr.n);
    for(int i= 0; i < nctx_out; ++i) ctx[i]= pr.tk[i];
    return;
   }
  }
  if(pr.n == 0) {
   nctx_out= 0;
   return;
  }
  ++pr.fetched;
  tok_push_back(w, pr.tk[0]);
  covB+= tb.node[pr.tk[0].s].len * pr.tk[0].m;
  for(int i= 1; i < pr.n; ++i) pr.tk[i - 1]= pr.tk[i], pr.pr[i - 1]= pr.pr[i];
  --pr.n;
 }
 nctx_out= 0;
}

// 一から組み立て直す保険。
inline void expand_rec(int s, std::string &out) {
 const SignatureTable &tb= sig_table();
 const Node &u= tb.node[s];
 if(u.type == 0) {
  out.push_back(char(u.a));
  return;
 }
 if(u.type == 1) {
  std::string t;
  expand_rec(u.a, t);
  for(int i= 0; i < u.cnt; ++i) out+= t;
  return;
 }
 for(int i= 0; i < u.cnt; ++i) expand_rec(tb.kids[u.a + i], out);
}

// 連結 a + b の根。
inline int concat_roots(int ra, int rb) {
 DPROF(prof::Timer _t(prof::ns_concat);)
 if(ra == 0) return rb;
 if(rb == 0) return ra;
 SignatureTable &tb= sig_table();
 const int lenA= tb.node[ra].len, lenB= tb.node[rb].len, total= lenA + lenB;
 Scratch &sc= scratch();
 Cursor cl, cr;
 cursor_build_left(ra, lenA, cl);
 cursor_build_right(rb, 0, cr);
 std::vector<Tok> *w= &sc.win, *nxt= &sc.win2;
 w->clear();
 int covA= 0, covB= 0;
 {
  Tok t;
  for(int i= 0; i < 2 && cursor_take(cl, 0, t); ++i) {
   tok_push_front(*w, t);
   covA+= tb.node[t.s].len * t.m;
  }
  for(int i= 0; i < 2 && cursor_take(cr, 0, t); ++i) {
   tok_push_back(*w, t);
   covB+= tb.node[t.s].len * t.m;
  }
 }
 int level= 0;
 const int guard= 4 * (std::max(tb.node[ra].height, tb.node[rb].height) + tb.node[ra].step + 8) + 64;
 Tok ctx[8];
 int nctx= 0;
 Pending pl, pr;
 for(int iters= 0; iters < guard; ++iters) {
  // この段の記号を取り直す (カーソルは段ごとに 1 回降下して作る)。
  if(covA < lenA) cursor_build_left(ra, lenA - covA, cl);
  if(covB < lenB) cursor_build_right(rb, covB, cr);
  pl= Pending(), pr= Pending();
  // 窓の両端が塊の境目に届くまで、左右を交互に広げる (左を足すと右端の run が変わる)。
  for(int inner= 0; inner < 128; ++inner) {
   const int wasA= covA, wasB= covB;
   extend_right_win(*w, cr, pr, rb, lenB, covB, 0, level, ctx, nctx);
   extend_left_win(*w, cl, pl, ra, lenA, covA, level);
   if(covA == wasA && covB == wasB) break;
  }
  // 窓が 1 個の塊のまま動かないときは、塊を 1 つずつ広げる。
  if(w->size() == 1 && covA + covB < total) {
   Tok t;
   bool grew= false;
   if(covB < lenB && (pr.n > 0 || cursor_take(cr, level, t))) {
    if(pr.n > 0) {
     t= pr.tk[0];
     for(int i= 1; i < pr.n; ++i) pr.tk[i - 1]= pr.tk[i], pr.pr[i - 1]= pr.pr[i];
     --pr.n;
    }
    tok_push_back(*w, t);
    covB+= tb.node[t.s].len * t.m;
    grew= true;
   }
   if(!grew && covA < lenA && (pl.n > 0 || cursor_take(cl, level, t))) {
    if(pl.n > 0) {
     t= pl.tk[0];
     for(int i= 1; i < pl.n; ++i) pl.tk[i - 1]= pl.tk[i], pl.pr[i - 1]= pl.pr[i];
     --pl.n;
    }
    tok_push_front(*w, t);
    covA+= tb.node[t.s].len * t.m;
    grew= true;
   }
   if(!grew) {
    ++stall_count;
    break;
   }
   continue;  // 同じ段で、窓の端を広げ直す
  }
  fold_window(*w, level, ctx, nctx, covA == lenA && covB == lenB, *nxt);
  if(nxt->size() == 1 && (*nxt)[0].m == 1 && tb.node[(*nxt)[0].s].len == total && covA == lenA && covB == lenB)
   return (*nxt)[0].s;
  ++level;
  nctx= 0;
  std::swap(w, nxt);
 }
 ++fallback_count;
 std::string s;
 expand_rec(ra, s);
 expand_rec(rb, s);
 return build_root(s);
}

// 分割の左の半分 [0, k)。
inline int build_prefix(int root, int k) {
 DPROF(prof::Timer _t(prof::ns_split);)
 SignatureTable &tb= sig_table();
 const int guard= 4 * (tb.node[root].height + tb.node[root].step + 8) + 64;
 Scratch &sc= scratch();
 Cursor cl;
 cursor_build_left(root, k, cl);
 std::vector<Tok> *w= &sc.win, *nxt= &sc.win2;
 w->clear();
 int cov= 0;
 {
  Tok t;
  for(int i= 0; i < 2 && cursor_take(cl, 0, t); ++i) {
   tok_push_front(*w, t);
   cov+= tb.node[t.s].len * t.m;
  }
 }
 int level= 0;
 Pending pl;
 for(int iters= 0; iters < guard; ++iters) {
  if(cov < k) cursor_build_left(root, k - cov, cl);
  pl= Pending();
  for(int inner= 0; inner < 128; ++inner) {
   const int was= cov;
   extend_left_win(*w, cl, pl, root, k, cov, level);
   if(cov == was) break;
  }
  if(w->size() == 1 && cov < k) {
   Tok t;
   if(pl.n > 0) {
    t= pl.tk[0];
    for(int i= 1; i < pl.n; ++i) pl.tk[i - 1]= pl.tk[i], pl.pr[i - 1]= pl.pr[i];
    --pl.n;
   } else if(!cursor_take(cl, level, t)) {
    break;
   }
   tok_push_front(*w, t);
   cov+= tb.node[t.s].len * t.m;
   continue;
  }
  fold_window(*w, level, nullptr, 0, cov == k, *nxt);
  if(nxt->size() == 1 && (*nxt)[0].m == 1 && tb.node[(*nxt)[0].s].len == k && cov == k) return (*nxt)[0].s;
  ++level;
  std::swap(w, nxt);
 }
 ++fallback_count;
 std::string s;
 expand_rec(root, s);
 s.resize(std::size_t(k));
 return build_root(s);
}

// 分割の右の半分 [k, n)。
inline int build_suffix(int root, int k) {
 DPROF(prof::Timer _t(prof::ns_split);)
 SignatureTable &tb= sig_table();
 const int n= tb.node[root].len, lenS= n - k;
 const int guard= 4 * (tb.node[root].height + tb.node[root].step + 8) + 64;
 Scratch &sc= scratch();
 Cursor cr;
 cursor_build_right(root, k, cr);
 std::vector<Tok> *w= &sc.win, *nxt= &sc.win2;
 w->clear();
 int cov= 0;
 {
  Tok t;
  for(int i= 0; i < 2 && cursor_take(cr, 0, t); ++i) {
   tok_push_back(*w, t);
   cov+= tb.node[t.s].len * t.m;
  }
 }
 int level= 0;
 Tok ctx[8];
 int nctx= 0;
 Pending pr;
 for(int iters= 0; iters < guard; ++iters) {
  if(cov < lenS) cursor_build_right(root, k + cov, cr);
  pr= Pending();
  for(int inner= 0; inner < 128; ++inner) {
   const int was= cov;
   extend_right_win(*w, cr, pr, root, lenS, cov, k, level, ctx, nctx);
   if(cov == was) break;
  }
  if(w->size() == 1 && cov < lenS) {
   Tok t;
   if(pr.n > 0) {
    t= pr.tk[0];
    for(int i= 1; i < pr.n; ++i) pr.tk[i - 1]= pr.tk[i], pr.pr[i - 1]= pr.pr[i];
    --pr.n;
   } else if(!cursor_take(cr, level, t)) {
    break;
   }
   tok_push_back(*w, t);
   cov+= tb.node[t.s].len * t.m;
   continue;
  }
  fold_window(*w, level, ctx, nctx, cov == lenS, *nxt);
  if(nxt->size() == 1 && (*nxt)[0].m == 1 && tb.node[(*nxt)[0].s].len == lenS && cov == lenS) return (*nxt)[0].s;
  ++level;
  nctx= 0;
  std::swap(w, nxt);
 }
 ++fallback_count;
 std::string s;
 expand_rec(root, s);
 return build_root(std::string_view(s).substr(k));
}

// 根の先頭 k 文字の根と、k 文字目から末尾までの根。片方だけ要るときは、もう片方を組まない。
inline int split_left(int root, int k) {
 const int n= root == 0 ? 0 : sig_table().node[root].len;
 if(k <= 0) return 0;
 if(k >= n) return root;
 return build_prefix(root, k);
}
inline int split_right(int root, int k) {
 const int n= root == 0 ? 0 : sig_table().node[root].len;
 if(k <= 0) return root;
 if(k >= n) return 0;
 return build_suffix(root, k);
}
inline void split_root(int root, int k, int &left, int &right) {
 const int n= root == 0 ? 0 : sig_table().node[root].len;
 if(k <= 0) {
  left= 0, right= root;
  return;
 }
 if(k >= n) {
  left= root, right= 0;
  return;
 }
 left= build_prefix(root, k);
 right= build_suffix(root, k);
}

// 試作の確認用。節の形を文字列にする (中身と切り方の一致を見る)。
inline std::string structure_dump(int root) {
 std::string out;
 if(root == 0) return out;
 auto rec= [&](auto &self, int s) -> void {
  const Node &u= sig_table().node[s];
  out+= std::to_string(u.type);
  out+= ':';
  out+= std::to_string(u.h);
  out+= ':';
  out+= std::to_string(u.len);
  out+= ':';
  out+= std::to_string(u.cnt);
  if(u.type == 0) return;
  out+= '(';
  if(u.type == 1) {
   self(self, u.a);
  } else {
   for(int i= 0; i < u.cnt; ++i) {
    if(i) out+= ',';
    self(self, sig_table().kids[u.a + i]);
   }
  }
  out+= ')';
 };
 rec(rec, root);
 return out;
}
}  // namespace dynstr_internal

// 署名の DAG で表した永続の文字列。位置と長さは int で、0 <= 位置 <= size() を前提にする。
// len を省くか負にするか末尾を超えるときは、末尾までを範囲にする (PersistentString と同じ)。
class SignatureString {
 public:
 SignatureString()= default;
 explicit SignatureString(std::string_view s): root_(dynstr_internal::build_root(s)) {}
 int size() const { return root_ == 0 ? 0 : dynstr_internal::sig_table().node[root_].len; }
 bool empty() const { return root_ == 0; }
 int height() const { return root_ == 0 ? 0 : dynstr_internal::sig_table().node[root_].height; }
 char operator[](int k) const {
  const std::vector<dynstr_internal::Node> &nd= dynstr_internal::sig_table().node;
  const std::vector<int> &kids= dynstr_internal::sig_table().kids;
  int s= root_, lvl= nd[root_].height;
  for(;;) {
   const dynstr_internal::Node &u= nd[s];
   if(u.type == 0) return char(u.a);
   if(lvl > u.height) {
    --lvl;
    continue;
   }
   if(u.type == 1) {
    k%= nd[u.a].len;
    s= u.a;
    --lvl;
   } else {
    const int *pf= &dynstr_internal::sig_table().kid_pref[u.a];
    int j= 0;
    while(k >= pf[j]) ++j;
    k-= j == 0 ? 0 : pf[j - 1];
    s= kids[u.a + j];
    --lvl;
   }
  }
 }
 std::string to_string() const {
  std::string out;
  out.reserve(size());
  if(root_ == 0) return out;
  const dynstr_internal::SignatureTable &tb= dynstr_internal::sig_table();
  if(dynstr_internal::stack_need(tb.node[root_].height, 0) <= dynstr_internal::STACK_CAP) {
   dynstr_internal::Seg2 st[dynstr_internal::STACK_CAP];
   to_string_core(tb.node, tb.kids, root_, st, out);
  } else {
   std::vector<dynstr_internal::Seg2> st(dynstr_internal::stack_need(tb.node[root_].height, 0));
   to_string_core(tb.node, tb.kids, root_, st.data(), out);
  }
  return out;
 }
 int compare(const SignatureString &o) const { return compare(0, -1, o, 0, -1); }
 int lcp(const SignatureString &o) const { return lcp(0, o, 0); }
 int compare(int pos1, int len1, const SignatureString &o, int pos2, int len2) const {
  const int n1= size(), n2= o.size();
  const int l1= len1 < 0 || pos1 + len1 > n1 ? n1 - pos1 : len1;
  const int l2= len2 < 0 || pos2 + len2 > n2 ? n2 - pos2 : len2;
  if(this == &o && pos1 == pos2 && l1 == l2) return 0;
  return dynstr_internal::compare_range(root_, pos1, l1, o.root_, pos2, l2);
 }
 int compare(int pos1, int len1, const SignatureString &o) const { return compare(pos1, len1, o, 0, o.size()); }
 int lcp(int i, const SignatureString &o, int j) const {
  const int lim= std::min(size() - i, o.size() - j);
  if(this == &o && i == j) return lim;
  return dynstr_internal::lcp_range(root_, i, o.root_, j, lim);
 }
 int lcp(int i, int j) const { return lcp(i, *this, j); }

 SignatureString substr(int pos, int len= -1) const {
  const int n= size();
  if(len < 0 || pos + len > n) len= n - pos;
  if(len <= 0) return SignatureString();
  if(pos == 0 && len == n) return *this;
  const int before= dynstr_internal::split_left(root_, pos + len);
  return of(dynstr_internal::split_right(before, pos));
 }
 SignatureString &operator+=(const SignatureString &rhs) {
  root_= dynstr_internal::concat_roots(root_, rhs.root_);
  return *this;
 }
 SignatureString &operator+=(std::string_view rhs) { return *this+= SignatureString(rhs); }
 friend SignatureString operator+(const SignatureString &a, const SignatureString &b) { return of(dynstr_internal::concat_roots(a.root_, b.root_)); }
 friend SignatureString operator+(const SignatureString &a, std::string_view b) { return of(dynstr_internal::concat_roots(a.root_, dynstr_internal::build_root(b))); }
 friend SignatureString operator+(std::string_view a, const SignatureString &b) { return of(dynstr_internal::concat_roots(dynstr_internal::build_root(a), b.root_)); }
 SignatureString &insert(int pos, const SignatureString &x) {
  int l, r;
  dynstr_internal::split_root(root_, pos, l, r);
  root_= dynstr_internal::concat_roots(dynstr_internal::concat_roots(l, x.root_), r);
  return *this;
 }
 SignatureString &insert(int pos, std::string_view x) { return insert(pos, SignatureString(x)); }
 SignatureString &erase(int pos, int len) {
  const int n= size();
  if(len < 0 || pos + len > n) len= n - pos;
  if(len <= 0) return *this;
  const int l= dynstr_internal::split_left(root_, pos);
  const int r= dynstr_internal::split_right(root_, pos + len);
  root_= dynstr_internal::concat_roots(l, r);
  return *this;
 }
 void push_back(char c) { root_= dynstr_internal::concat_roots(root_, 1 + (unsigned char)c); }
 void push_front(char c) { root_= dynstr_internal::concat_roots(1 + (unsigned char)c, root_); }
 char pop_back() {
  const int n= size();
  const char c= (*this)[n - 1];
  root_= dynstr_internal::split_left(root_, n - 1);
  return c;
 }
 char pop_front() {
  const char c= (*this)[0];
  root_= dynstr_internal::split_right(root_, 1);
  return c;
 }
 void truncate(int k) {
  const int n= size();
  if(k <= 0) {
   root_= 0;
   return;
  }
  if(k >= n) return;
  root_= dynstr_internal::split_left(root_, k);
 }
 friend bool operator==(const SignatureString &a, const SignatureString &b) {
  if(a.root_ == b.root_) return true;
  return a.size() == b.size() && a.compare(b) == 0;
 }
 friend bool operator!=(const SignatureString &a, const SignatureString &b) { return !(a == b); }
 friend bool operator<(const SignatureString &a, const SignatureString &b) { return a.compare(b) < 0; }
 friend bool operator<=(const SignatureString &a, const SignatureString &b) { return a.compare(b) <= 0; }
 friend bool operator>(const SignatureString &a, const SignatureString &b) { return a.compare(b) > 0; }
 friend bool operator>=(const SignatureString &a, const SignatureString &b) { return a.compare(b) >= 0; }

 int root() const { return root_; }
 private:
 static SignatureString of(int rt) {
  SignatureString s;
  s.root_= rt;
  return s;
 }
 static void to_string_core(const std::vector<dynstr_internal::Node> &nd, const std::vector<int> &kids, int root,
                            dynstr_internal::Seg2 *st, std::string &out) {
  int ns= 0;
  st[ns++]= {root, nd[root].height, 1};
  while(ns) {
   const dynstr_internal::Seg2 t= st[--ns];
   const dynstr_internal::Node &u= nd[t.s];
   if(t.lvl > u.height) {
    st[ns++]= {t.s, t.lvl - 1, t.mult};
    continue;
   }
   if(u.type == 0) {
    out.append(std::size_t(t.mult), char(u.a));
    continue;
   }
   if(u.type == 1) {
    st[ns++]= {u.a, t.lvl - 1, t.mult * u.cnt};
    continue;
   }
   if(t.mult > 1) st[ns++]= {t.s, t.lvl, t.mult - 1};
   for(int i= u.cnt - 1; i >= 0; --i) st[ns++]= {kids[u.a + i], t.lvl - 1, 1};
  }
 }
 int root_= 0;
};
