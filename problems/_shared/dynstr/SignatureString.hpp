#pragma once
// 署名の DAG で表した永続の文字列 SignatureString。静的な構築に加えて、連結と分割を持つ。
// 口は NeoLibrary の PersistentString に寄せてある (substr、insert、erase、両端の追加と削除、truncate)。
//
// 作り:
// - 文字 0〜255 は、ほかの署名を作る前に署名 1〜256 へ固定する。
// - それ以外の署名は、対 (a, b) と run (a, 回数) の辞書から作る。辞書は開番地法のハッシュ表で、鍵がぶつかった候補は子の署名の番号を比べて確かめる。したがって答えは厳密。
// - 組み立ては段を重ねる。各段で、同じ署名の連続を run にまとめ、署名ごとの優先度が両隣より小さい所で塊に切り、塊を左から対に畳む。
// - 優先度は署名の番号のハッシュで、段に依らず、署名ごとに固定。種は実行ごとの乱数で、種が変えるのは塊の境界、段数、木の高さ、問い合わせで触る署名の数だけ。署名の展開 (中身) は変わらないので、同じ中身は同じ署名になり、一致、大小、LCP の答えは優先度に依らない (速さだけが変わる)。
// - 位置 i と j の LCP と大小は、根から i と j まで降りた残りの列を比べて求める。同じ署名は段が違っても展開が同じなので、繰り返しごと飛ばせる。段が食い違うときだけ 1 段降りる。かかる時間は O(高さ) で、問い合わせで署名も節も作らない。
// - 署名の置き場と辞書はプロセスで 1 つ (PersistentString の置き場と同じ)。別の SignatureString どうしも比べられる。
//
// 連結と分割 (継ぎ目だけを作り直す):
// - 各署名は、その中身を組み立てた段 (Shrink の回数) を step に持つ。step は中身だけで決まり、同じ中身はどこでも同じ step になる。
// - 段 l の層 X_l は、文字から l 回 Shrink した列。X_l は、step が l 以下になった署名を 1 個の記号として持つ。ここから、根の右端 (左端) の k 個の記号を O(高さ + k) で取り出せる (layer_tail / layer_head、位置を指定する layer_tail_at / layer_head_at、境目の判定 layer_boundary)。
// - 連結 a + b は、a の右端と b の左端の周りの窓だけを、段 0 から順に組み直す。窓は、各段で「塊の始まり」と「塊の終わり」に届くまで、a と b 自身の層から記号を足して広げる。窓の外は a と b の層がそのまま使える (継ぎ目から離れた所では、足した文字列の解析は a と b の解析に一致する)。
// - 窓の各段の畳み方は、一から組み立てる build_root と同じ (RLE、優先度の局所極小、塊の左からの対) なので、作られる署名は一から組み立てた署名と同じ番号になる。
// - 分割は、切る位置の左右で同じことをする。左の半分は右端を切った位置にした窓、右の半分は左端を切った位置にした窓で、文脈は元の文字列の層から取る。
// - 1 回の連結と分割で作る署名は O(高さ)。古い版の署名は書き換えないので、版は根の番号を持つだけで写せる (永続)。
// - 使わなくなった署名を詰める gc はまだ作っていない。
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace dynstr_internal {
using u64= std::uint64_t;
// 試作の測定用。窓の不変条件が崩れて一から組み直した回数。
inline long long fallback_count= 0;
inline long long stall_count= 0;

// 署名の節。type は 0 が文字、1 が対、2 が run。
//   type 0: a に文字の値 (0〜255)。len は 1、height は 0、step は 0。
//   type 1: a と b は子の署名の番号。展開は val(a) + val(b)。
//   type 2: a は子の署名の番号、b は繰り返しの回数。展開は val(a) を b 回。
// first は展開の先頭の文字、len は展開の長さ、height は展開の木の高さ、left_len は左の子 (run なら子) の展開の長さ。
// step は、その署名が何回目の Shrink で作られたか (文字は 0)。段ごとの層 X_l の計算に使う。
struct Sig {
 int type;
 int a;
 int b;
 int height;
 int len;
 int left_len;
 int step;
 unsigned char first;
};

inline u64 mix64(u64 z) {
 z+= 0x9E3779B97F4A7C15ull;
 z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
 z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
 return z ^ (z >> 31);
}

// 優先度の種。実行ごとの乱数で、答えには依らず、段数と速さだけが変わる。
// 種を固定して検査したいときは、DYNASTR_PRIORITY_SALT を定義する。
#ifdef DYNASTR_PRIORITY_SALT
inline u64 priority_salt_value() { return u64(DYNASTR_PRIORITY_SALT); }
#else
inline u64 priority_salt_value() {
 static const u64 v= [] {
  u64 x= u64(std::chrono::steady_clock::now().time_since_epoch().count());
  x^= u64(reinterpret_cast<std::uintptr_t>(&x)) >> 4;  // ASLR のゆらぎも混ぜる
  return mix64(x);
 }();
 return v;
}
#endif

// 署名の優先度。署名の番号だけから決まり、段に依らない。
inline u64 priority(int id) { return mix64(u64(id) * 0x9E3779B97F4A7C15ull + priority_salt_value() * 0xD6E8FEB86659FD93ull); }

// 署名の置き場と、対と run の辞書。開番地法で、鍵がぶつかった候補は子の署名の番号を比べて確かめる。
struct SignatureTable {
 std::vector<Sig> sig;
 std::vector<int> pair_slot, run_slot;
 int pair_used= 0, run_used= 0;
 // 試作の測定用。直近の組み立ての段数。
 int levels= 0;

 SignatureTable() {
  sig.reserve(1 << 17);
  sig.push_back({-1, 0, 0, -1, 0, 0, 0, 0});
  for(int c= 0; c < 256; ++c) sig.push_back({0, c, 0, 0, 1, 0, 0, (unsigned char)c});
  pair_slot.assign(1 << 10, 0);
  run_slot.assign(1 << 10, 0);
 }

 int new_sig(int type, int a, int b, int height, int len, int left_len, int step, unsigned char first) {
  sig.push_back({type, a, b, height, len, left_len, step, first});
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

 // type 1 (対) か type 2 (run) の署名を辞書から引く。無ければ作る。step は作るときの段。
 int intern(int type, int a, int b, int step) {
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
  const int id= new_sig(type, a, b, h, len, sig[a].len, step, sig[a].first);
  slot[i]= id;
  if(++used * 2 > int(slot.size())) rehash(slot);
  return id;
 }

 int pair_sig(int a, int b, int step) { return intern(1, a, b, step); }
 int run_sig(int a, int count, int step) { return intern(2, a, count, step); }
 // RLE の 1 個 (m 個の同じ署名) の署名。m が 1 なら元の署名。
 int rle_token(int s, int m, int step) { return m == 1 ? s : intern(2, s, m, step); }
 bool less_prio(int x, int y) const {
  const u64 px= priority(x), py= priority(y);
  return px != py ? px < py : x < y;
 }
};

// 署名の置き場。プロセスで 1 つを共有する。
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
   rle.push_back(j - i == 1 ? cur[i] : tb.run_sig(cur[i], j - i, tb.levels));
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
   for(int q= i + 1; q < j; ++q) cs= tb.pair_sig(cs, rle[q], tb.levels);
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

// ──── 連結と分割 ────
// 層 X_l の 1 個 (RLE の 1 個)。署名 s の記号を m 個並べたもの。
struct LPair {
 int s;
 int m;
};

inline void lp_push_back(std::vector<LPair> &v, LPair p) {
 if(p.m <= 0) return;
 if(!v.empty() && v.back().s == p.s) v.back().m+= p.m;
 else v.push_back(p);
}
inline void lp_push_front(std::vector<LPair> &v, LPair p) {
 if(p.m <= 0) return;
 if(!v.empty() && v.front().s == p.s) v.front().m+= p.m;
 else v.insert(v.begin(), p);
}
inline int lp_len(const LPair &p) { return p.m * sig_table().sig[p.s].len; }
inline int lp_list_len(const std::vector<LPair> &v) {
 int t= 0;
 for(const LPair &p: v) t+= lp_len(p);
 return t;
}

// 1 つの署名の層 X_l の末尾 (先頭) を、右 (左) から k 個まで out の前 (後ろ) に足す。
// 戻り値は、層を全部足し切ったら真。
inline bool layer_tail(int s, int l, int k, std::vector<LPair> &out) {
 const std::vector<Sig> &sig= sig_table().sig;
 if(s == 0) return true;
 const Sig &u= sig[s];
 if(u.type == 0) {
  lp_push_front(out, {s, 1});
  return true;
 }
 if(l >= u.step) {
  lp_push_front(out, {s, 1});
  return true;
 }
 if(u.type == 1) {
  const bool rb= layer_tail(u.b, l, k, out);
  if(!rb || int(out.size()) >= k) return false;
  return layer_tail(u.a, l, k, out);
 }
 // run (a, c): 末尾は最後の 1 個の中にある。
 const int start= int(out.size());
 const bool ra= layer_tail(u.a, l, k, out);
 const int added= int(out.size()) - start;
 if(!ra || added >= k) return false;
 std::vector<LPair> base(out.begin(), out.begin() + added);  // 1 個分の層の全部
 std::vector<LPair> right(out.begin() + added, out.end());   // この run より右の記号
 // 繰り返しの RLE の個数と、run 全体を足し切ったか。
 const int r= int(base.size());
 long long total;
 if(r == 1) total= 1;
 else if(base.front().s == base.back().s) total= r + (long long)(u.b - 1) * (r - 1);
 else total= (long long)r * u.b;
 out.assign(base.begin(), base.end());
 bool full;
 if(total <= k) {
  // 全部収まる: 繰り返しをそのまま作る (1 個の署名なら 1 回で掛ける)。
  if(r == 1) {
   out.assign(1, LPair{base[0].s, base[0].m * u.b});
  } else {
   std::vector<LPair> rep;
   for(int i= 0; i < u.b; ++i)
    for(const LPair &p: base) lp_push_back(rep, p);
   out.swap(rep);
  }
  full= true;
 } else {
  // 末尾の k 個だけ作る。
  std::vector<LPair> rev;  // 右から左
  if(r == 1) rev.push_back({base[0].s, base[0].m * u.b});
  else if(base.front().s == base.back().s) {
   // 列 = p1..p_{r-1} + (q + p2..p_{r-1}) × (c-1) + pr, q = (pr + p1)
   const LPair q{base.back().s, base.back().m + base.front().m};
   rev.push_back(base.back());
   for(int rep_i= 0; rep_i < u.b - 1 && int(rev.size()) < k; ++rep_i) {
    for(int i= r - 2; i >= 1 && int(rev.size()) < k; --i) rev.push_back(base[i]);
    if(int(rev.size()) < k) rev.push_back(q);
   }
   for(int i= r - 2; i >= 0 && int(rev.size()) < k; --i) rev.push_back(base[i]);
  } else {
   for(int rep_i= 0; rep_i < u.b && int(rev.size()) < k; ++rep_i)
    for(int i= r - 1; i >= 0 && int(rev.size()) < k; --i) rev.push_back(base[i]);
  }
  out.clear();
  for(int i= int(rev.size()) - 1; i >= 0; --i) lp_push_back(out, rev[i]);
  full= (long long)out.size() >= total;
 }
 for(const LPair &p: right) lp_push_back(out, p);
 return full;
}

inline bool layer_head(int s, int l, int k, std::vector<LPair> &out) {
 const std::vector<Sig> &sig= sig_table().sig;
 if(s == 0) return true;
 const Sig &u= sig[s];
 if(u.type == 0) {
  lp_push_back(out, {s, 1});
  return true;
 }
 if(l >= u.step) {
  lp_push_back(out, {s, 1});
  return true;
 }
 if(u.type == 1) {
  const bool ra= layer_head(u.a, l, k, out);
  if(!ra || int(out.size()) >= k) return false;
  return layer_head(u.b, l, k, out);
 }
 const int start= int(out.size());
 const bool ra= layer_head(u.a, l, k, out);
 const int added= int(out.size()) - start;
 if(!ra || added >= k) return false;
 std::vector<LPair> base(out.end() - added, out.end());
 out.resize(start);
 const int r= int(base.size());
 long long total;
 if(r == 1) total= 1;
 else if(base.front().s == base.back().s) total= r + (long long)(u.b - 1) * (r - 1);
 else total= (long long)r * u.b;
 bool full;
 if(total <= k) {
  if(r == 1) {
   lp_push_back(out, LPair{base[0].s, base[0].m * u.b});
  } else {
   for(int i= 0; i < u.b; ++i)
    for(const LPair &p: base) lp_push_back(out, p);
  }
  full= true;
 } else {
  std::vector<LPair> full_l;
  if(r == 1) full_l.push_back({base[0].s, base[0].m * u.b});
  else if(base.front().s == base.back().s) {
   const LPair q{base.back().s, base.back().m + base.front().m};
   for(int i= 0; i < r - 1 && int(full_l.size()) < k; ++i) lp_push_back(full_l, base[i]);
   for(int rep_i= 0; rep_i < u.b - 1 && int(full_l.size()) < k; ++rep_i) {
    lp_push_back(full_l, q);
    for(int i= 1; i < r - 1 && int(full_l.size()) < k; ++i) lp_push_back(full_l, base[i]);
   }
   if(int(full_l.size()) < k) lp_push_back(full_l, base.back());
  } else {
   for(int rep_i= 0; rep_i < u.b && int(full_l.size()) < k; ++rep_i)
    for(int i= 0; i < r && int(full_l.size()) < k; ++i) lp_push_back(full_l, base[i]);
  }
  for(const LPair &p: full_l) lp_push_back(out, p);
  full= false;
 }
 return full;
}

// pos が層 X_l の記号の境目か。0 と末尾も真。
inline bool layer_boundary(int s, int l, int pos) {
 if(pos <= 0 || pos >= sig_table().sig[s].len) return true;
 const Sig *sig= sig_table().sig.data();
 // 下りながら、pos がちょうど子の境目に来るかを見る。
 for(;;) {
  const Sig &u= sig[s];
  if(l >= u.step) return false;
  if(u.type == 1) {
   const int la= sig[u.a].len;
   if(pos < la) {
    s= u.a;
    continue;
   }
   if(pos == la) return true;
   pos-= la;
   s= u.b;
   continue;
  }
  const int w= sig[u.a].len;
  if(pos % w == 0) return true;
  pos%= w;
  s= u.a;
 }
}

// 層 X_l の、pos で終わる末尾 (pos から始まる先頭) を k 個まで out の前 (後ろ) に足す。pos は記号の境目。
inline void layer_tail_at(int s, int l, int pos, int k, std::vector<LPair> &out) {
 if(pos <= 0) return;
 const std::vector<Sig> &sig= sig_table().sig;
 const Sig &u= sig[s];
 if(pos >= u.len) {
  layer_tail(s, l, k, out);
  return;
 }
 if(u.type == 0) {
  lp_push_front(out, {s, 1});
  return;
 }
 if(l >= u.step) return;  // 境目のはずなので、ここへは来ない
 if(u.type == 1) {
  const int la= sig[u.a].len;
  if(pos <= la) {
   layer_tail_at(u.a, l, pos, k, out);
  } else {
   const int before= lp_list_len(out);
   layer_tail_at(u.b, l, pos - la, k, out);
   if(lp_list_len(out) - before == pos - la) layer_tail(u.a, l, k, out);
  }
  return;
 }
 const int w= sig[u.a].len;
 const int t= pos / w, r= pos % w;
 if(l >= sig[u.a].step) {
  if(r != 0) return;  // 境目のはずなので、ここへは来ない
  if(t > 0) lp_push_front(out, {u.a, t});
  return;
 }
 // run の中身の層を 1 個ずつたどる。
 if(r > 0) {
  const int before= lp_list_len(out);
  layer_tail_at(u.a, l, r, k, out);
  if(lp_list_len(out) - before != r) return;
 }
 for(int cc= 0; cc < t && int(out.size()) < k; ++cc) {
  const int before= lp_list_len(out);
  layer_tail(u.a, l, k, out);
  if(lp_list_len(out) - before != w) break;
 }
}

inline void layer_head_at(int s, int l, int pos, int k, std::vector<LPair> &out) {
 const std::vector<Sig> &sig= sig_table().sig;
 if(pos >= sig[s].len) return;
 const Sig &u= sig[s];
 if(pos <= 0) {
  layer_head(s, l, k, out);
  return;
 }
 if(u.type == 0) {
  lp_push_back(out, {s, 1});
  return;
 }
 if(l >= u.step) return;  // 境目のはずなので、ここへは来ない
 if(u.type == 1) {
  const int la= sig[u.a].len;
  if(pos < la) {
   const int before= lp_list_len(out);
   layer_head_at(u.a, l, pos, k, out);
   if(lp_list_len(out) - before == la - pos) layer_head(u.b, l, k, out);
  } else {
   layer_head_at(u.b, l, pos - la, k, out);
  }
  return;
 }
 const int w= sig[u.a].len, c= u.b;
 const int t= pos / w, r= pos % w;
 if(l >= sig[u.a].step) {
  if(r != 0) return;  // 境目のはずなので、ここへは来ない
  if(c > t) lp_push_back(out, {u.a, c - t});
  return;
 }
 if(r > 0) {
  const int before= lp_list_len(out);
  layer_head_at(u.a, l, r, k, out);
  if(lp_list_len(out) - before != w - r) return;
 }
 for(int cc= t + (r > 0 ? 1 : 0); cc < c && int(out.size()) < k; ++cc) {
  const int before= lp_list_len(out);
  layer_head(u.a, l, k, out);
  if(lp_list_len(out) - before != w) break;
 }
}

// 窓 (層 l の RLE の列) の塊を 1 段畳む。窓の両端は塊の境目であること。
inline std::vector<LPair> fold_window(const std::vector<LPair> &w, int l) {
 SignatureTable &tb= sig_table();
 const int k= int(w.size());
 std::vector<int> tok(k);
 for(int i= 0; i < k; ++i) tok[i]= tb.rle_token(w[i].s, w[i].m, l + 1);
 std::vector<char> bound(k, 0);
 bound[0]= 1;
 for(int i= 1; i + 1 < k; ++i) bound[i]= tb.less_prio(tok[i], tok[i - 1]) && tb.less_prio(tok[i], tok[i + 1]);
 std::vector<LPair> out;
 out.reserve(k / 2 + 1);
 int i= 0;
 for(;;) {
  int j= i + 1;
  while(j < k && !bound[j]) ++j;
  int cs= tok[i];
  for(int q= i + 1; q < j; ++q) cs= tb.pair_sig(cs, tok[q], l + 1);
  lp_push_back(out, {cs, 1});
  if(j >= k) break;
  i= j;
 }
 return out;
}

// pos のすぐ左の RLE の 1 個を、run を切らずに取る。pair の表現は隣の同じ署名をまとめるので、
// 予算で切れてしまうときは、隣と違う署名が来るまで予算を増やす。
inline bool fetch_left_run(int s, int l, int pos, LPair &out) {
 std::vector<LPair> ctx;
 for(int k= 2;; k*= 2) {
  ctx.clear();
  layer_tail_at(s, l, pos, k, ctx);
  if(ctx.empty()) return false;
  // ctx の先頭が run の先頭か (2 番目と署名が違うか、層の先頭まで来たか)
  const size_t n= ctx.size();
  if(n >= 2 && ctx[n - 1].s == ctx[n - 2].s) {
   if(k > (1 << 20)) { out= ctx.back(); return true; }
   continue;  // 予算で run が切れている
  }
  out= ctx.back();
  return true;
 }
}
inline bool fetch_right_run(int s, int l, int pos, LPair &out) {
 std::vector<LPair> ctx;
 for(int k= 2;; k*= 2) {
  ctx.clear();
  layer_head_at(s, l, pos, k, ctx);
  if(ctx.empty()) return false;
  if(ctx.size() >= 2 && ctx[0].s == ctx[1].s) {
   if(k > (1 << 20)) { out= ctx.front(); return true; }
   continue;
  }
  out= ctx.front();
  return true;
 }
}

// 連結の窓の左端を、塊の始まりに届くまで広げる。cov は a の末尾から覆った文字数。
// 文脈は a の層 X_l から取る。塊の始まりと、次の段でも境目になるところまで広げる。
inline bool extend_left(std::vector<LPair> &w, int &cov, int ra, int lenA, int l, int next_right_token, bool force= false) {
 SignatureTable &tb= sig_table();
 bool forced= false;
 while(cov < lenA) {
  const int pos= lenA - cov;
  if(!layer_boundary(ra, l, pos)) return false;  // 来ないはず
  LPair tp;
  if(!fetch_left_run(ra, l, pos, tp)) return false;
  if(tp.s == w[0].s) {
   lp_push_front(w, tp), cov+= lp_len(tp);
   continue;
  }
  if(force && !forced) {
   forced= true;
   lp_push_front(w, tp), cov+= lp_len(tp);
   continue;
  }
  const int t0= tb.rle_token(w[0].s, w[0].m, l + 1);
  const int tprev= tb.rle_token(tp.s, tp.m, l + 1);
  const int t1= w.size() >= 2 ? tb.rle_token(w[1].s, w[1].m, l + 1) : next_right_token;
  if(t1 >= 0 && tb.less_prio(t0, tprev) && tb.less_prio(t0, t1) && layer_boundary(ra, l + 1, pos)) return true;
  lp_push_front(w, tp), cov+= lp_len(tp);
 }
 return true;  // 文字列の先頭まで来た
}

// 連結の窓の右端を、塊の終わりに届くまで広げる。cov は b の先頭から覆った文字数。
inline bool extend_right(std::vector<LPair> &w, int &cov, int rb, int lenB, int l, bool force= false) {
 SignatureTable &tb= sig_table();
 bool forced= false;
 while(cov < lenB) {
  const int pos= cov;
  if(!layer_boundary(rb, l, pos)) return false;  // 来ないはず
  LPair tq;
  if(!fetch_right_run(rb, l, pos, tq)) return false;
  if(!w.empty() && tq.s == w.back().s) {
   lp_push_back(w, tq), cov+= lp_len(tq);
   continue;
  }
  if(force && !forced) {
   forced= true;
   lp_push_back(w, tq), cov+= lp_len(tq);
   continue;
  }
  const int tlast= tb.rle_token(w.back().s, w.back().m, l + 1);
  const int tnext= tb.rle_token(tq.s, tq.m, l + 1);
  LPair tq2;
  const int tnext2= (pos + lp_len(tq) < lenB && fetch_right_run(rb, l, pos + lp_len(tq), tq2)) ? tb.rle_token(tq2.s, tq2.m, l + 1) : -1;
  const bool ok1= tnext2 >= 0 && tb.less_prio(tnext, tlast) && tb.less_prio(tnext, tnext2) && layer_boundary(rb, l + 1, pos);
  if(ok1) return true;
  lp_push_back(w, tq), cov+= lp_len(tq);
 }
 return true;  // 文字列の末尾まで来た
}

// 一から組み立て直す保険。窓の不変条件が崩れたときにだけ使う (正しさは保つが O(n))。
inline int rebuild_concat(int ra, int rb) {
 ++fallback_count;
 auto expand_to= [](int root, std::string &out, auto &self) -> void {
  if(root == 0) return;
  const Sig &u= sig_table().sig[root];
  if(u.type == 0) {
   out.push_back(char(u.a));
   return;
  }
  if(u.type == 1) {
   self(u.a, out, self);
   self(u.b, out, self);
   return;
  }
  std::string t;
  self(u.a, t, self);
  for(int i= 0; i < u.b; ++i) out+= t;
 };
 std::string s;
 expand_to(ra, s, expand_to);
 expand_to(rb, s, expand_to);
 return build_root(s);
}

// 連結 a + b の根。
inline int concat_roots(int ra, int rb) {
 if(ra == 0) return rb;
 if(rb == 0) return ra;
 SignatureTable &tb= sig_table();
 const int lenA= tb.sig[ra].len, lenB= tb.sig[rb].len, total= lenA + lenB;
 int initA= 2, initB= 2;
 const int guard= 4 * (std::max(tb.sig[ra].height, tb.sig[rb].height) + 2) + 64;
 for(int attempt= 0; attempt < 64; ++attempt) {
  std::vector<LPair> w;
  {
   std::vector<LPair> lp, rp;
   layer_tail(ra, 0, initA, lp);
   layer_head(rb, 0, initB, rp);
   int covA= lp_list_len(lp), covB= lp_list_len(rp);
   for(const LPair &p: lp) lp_push_back(w, p);
   for(const LPair &p: rp) lp_push_back(w, p);
   int l= 0;
   bool restart= false;
   for(int iters= 0; iters < guard; ++iters) {
    // 左右の端は互いに影響する (左を足すと、右端の run の長さが変わりうる) ので、
    // どちらも広がらなくなるまで交互に広げる。
    for(;;) {
     const int wasA= covA, wasB= covB;
     if(!extend_right(w, covB, rb, lenB, l)) {
      initB= initB > (1 << 20) ? (1 << 20) : initB * 2, restart= true;
      break;
     }
     int next_right_token= -1;
     if(w.size() == 1 && covB < lenB) {
      LPair rc;
      if(fetch_right_run(rb, l, covB, rc)) next_right_token= tb.rle_token(rc.s, rc.m, l + 1);
     }
     if(!extend_left(w, covA, ra, lenA, l, next_right_token)) {
      initA= initA > (1 << 20) ? (1 << 20) : initA * 2, restart= true;
      break;
     }
     if(covA == wasA && covB == wasB) break;
    }
    if(restart) break;
    std::vector<LPair> nxt= fold_window(w, l);
    if(nxt.size() == 1 && nxt[0].m == 1 && tb.sig[nxt[0].s].len == total && covA == lenA && covB == lenB) return nxt[0].s;
    if(nxt.size() == 1 && w.size() == 1 && nxt[0].s == w[0].s) {
     // 窓が 1 個の塊のまま動かない: 塊を 1 つずつ広げる。
     bool grew= false;
     if(covB < lenB) {
      const int was= covB;
      if(!extend_right(w, covB, rb, lenB, l, true)) {
       initB= initB > (1 << 20) ? (1 << 20) : initB * 2, restart= true;
       break;
      }
      grew|= covB != was;
     }
     if(covA < lenA) {
      const int was= covA;
      if(!extend_left(w, covA, ra, lenA, l, -1, true)) {
       initA= initA > (1 << 20) ? (1 << 20) : initA * 2, restart= true;
       break;
      }
      grew|= covA != was;
     }
     if(!grew) { ++stall_count; break; }  // 来ないはず (窓が文字列全体で 1 個なら根として返っている)
     continue;
    }
    ++l;
    w.swap(nxt);
   }
   if(!restart) break;
  }
 }
 return rebuild_concat(ra, rb);
}

// 分割の左の半分 [0, k)。右端を切った位置にした窓を、元の文字列の層を文脈にして組み直す。
inline int build_prefix(int root, int k) {
 SignatureTable &tb= sig_table();
 int init= 2;
 const int guard= 4 * (tb.sig[root].height + 2) + 64;
 for(int attempt= 0; attempt < 64; ++attempt) {
  std::vector<LPair> w;
  layer_tail_at(root, 0, k, init, w);
  int cov= lp_list_len(w);
  int l= 0;
  bool restart= false;
  for(int iters= 0; iters < guard; ++iters) {
   // 左端を塊の始まりに届くまで広げる (右端は切った位置そのもの)。
   while(cov < k) {
    const int pos= k - cov;
    if(!layer_boundary(root, l, pos)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    LPair tp;
    if(!fetch_left_run(root, l, pos, tp)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    if(tp.s == w[0].s) {
     lp_push_front(w, tp), cov+= lp_len(tp);
     continue;
    }
    const int t0= tb.rle_token(w[0].s, w[0].m, l + 1);
    const int tprev= tb.rle_token(tp.s, tp.m, l + 1);
    const int t1= w.size() >= 2 ? tb.rle_token(w[1].s, w[1].m, l + 1) : -1;
    if(t1 >= 0 && tb.less_prio(t0, tprev) && tb.less_prio(t0, t1) && layer_boundary(root, l + 1, pos)) break;
    lp_push_front(w, tp), cov+= lp_len(tp);
   }
   if(restart) break;
   std::vector<LPair> nxt= fold_window(w, l);
   if(nxt.size() == 1 && nxt[0].m == 1 && tb.sig[nxt[0].s].len == k && cov == k) return nxt[0].s;
   if(nxt.size() == 1 && w.size() == 1 && nxt[0].s == w[0].s) {
    if(cov >= k) break;  // 来ないはず
    const int pos= k - cov;
    if(!layer_boundary(root, l, pos)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    LPair ctp;
    if(!fetch_left_run(root, l, pos, ctp)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    lp_push_front(w, ctp), cov+= lp_len(ctp);
    continue;
   }
   ++l;
   w.swap(nxt);
  }
  if(!restart) break;
 }
 // 保険: 一から組み直す。
 ++fallback_count;
 ++fallback_count;
 std::string s;
 {
  auto expand_to= [](int r, std::string &out, auto &self) -> void {
   if(r == 0) return;
   const Sig &u= sig_table().sig[r];
   if(u.type == 0) {
    out.push_back(char(u.a));
    return;
   }
   if(u.type == 1) {
    self(u.a, out, self);
    self(u.b, out, self);
    return;
   }
   std::string t;
   self(u.a, t, self);
   for(int i= 0; i < u.b; ++i) out+= t;
  };
  expand_to(root, s, expand_to);
 }
 return build_root(std::string_view(s).substr(0, k));
}

// 分割の右の半分 [k, n)。
inline int build_suffix(int root, int k) {
 SignatureTable &tb= sig_table();
 const int n= tb.sig[root].len, lenS= n - k;
 int init= 2;
 const int guard= 4 * (tb.sig[root].height + 2) + 64;
 for(int attempt= 0; attempt < 64; ++attempt) {
  std::vector<LPair> w;
  layer_head_at(root, 0, k, init, w);
  int cov= lp_list_len(w);
  int l= 0;
  bool restart= false;
  for(int iters= 0; iters < guard; ++iters) {
   while(cov < lenS) {
    const int pos= k + cov;
    if(!layer_boundary(root, l, pos)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    LPair tq;
    if(!fetch_right_run(root, l, pos, tq)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    if(tq.s == w.back().s) {
     lp_push_back(w, tq), cov+= lp_len(tq);
     continue;
    }
    const int tlast= tb.rle_token(w.back().s, w.back().m, l + 1);
    const int tnext= tb.rle_token(tq.s, tq.m, l + 1);
    LPair tq2;
    const int tnext2= (pos + lp_len(tq) < n && fetch_right_run(root, l, pos + lp_len(tq), tq2)) ? tb.rle_token(tq2.s, tq2.m, l + 1) : -1;
    if(tnext2 >= 0 && tb.less_prio(tnext, tlast) && tb.less_prio(tnext, tnext2) && layer_boundary(root, l + 1, pos)) break;
    lp_push_back(w, tq), cov+= lp_len(tq);
   }
   if(restart) break;
   std::vector<LPair> nxt= fold_window(w, l);
   if(nxt.size() == 1 && nxt[0].m == 1 && tb.sig[nxt[0].s].len == lenS && cov == lenS) return nxt[0].s;
   if(nxt.size() == 1 && w.size() == 1 && nxt[0].s == w[0].s) {
    if(cov >= lenS) break;  // 来ないはず
    const int pos= k + cov;
    if(!layer_boundary(root, l, pos)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    LPair ctq;
    if(!fetch_right_run(root, l, pos, ctq)) {
     init= init > (1 << 20) ? (1 << 20) : init * 2, restart= true;
     break;
    }
    lp_push_back(w, ctq), cov+= lp_len(ctq);
    continue;
   }
   ++l;
   w.swap(nxt);
  }
  if(!restart) break;
 }
 ++fallback_count;
 std::string s;
 {
  auto expand_to= [](int r, std::string &out, auto &self) -> void {
   if(r == 0) return;
   const Sig &u= sig_table().sig[r];
   if(u.type == 0) {
    out.push_back(char(u.a));
    return;
   }
   if(u.type == 1) {
    self(u.a, out, self);
    self(u.b, out, self);
    return;
   }
   std::string t;
   self(u.a, t, self);
   for(int i= 0; i < u.b; ++i) out+= t;
  };
  expand_to(root, s, expand_to);
 }
 return build_root(std::string_view(s).substr(k));
}

// 根の先頭 k 文字の根と、k 文字目から末尾までの根。片方だけ要るときは、もう片方を組まない。
inline int split_left(int root, int k) {
 const int n= root == 0 ? 0 : sig_table().sig[root].len;
 if(k <= 0) return 0;
 if(k >= n) return root;
 return build_prefix(root, k);
}
inline int split_right(int root, int k) {
 const int n= root == 0 ? 0 : sig_table().sig[root].len;
 if(k <= 0) return root;
 if(k >= n) return 0;
 return build_suffix(root, k);
}

// 根を k 文字で 2 つに割る。k が 0 か末尾のときは、空と元の根を返す。
inline void split_root(int root, int k, int &left, int &right) {
 const int n= root == 0 ? 0 : sig_table().sig[root].len;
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
}  // namespace dynstr_internal

// 署名の DAG で表した永続の文字列。位置と長さは int で、0 <= 位置 <= size() を前提にする (std::string と同じく範囲は確かめない)。
// len を省くか負にするか末尾を超えるときは、末尾までを範囲にする (PersistentString と同じ)。
class SignatureString {
 public:
 SignatureString()= default;
 explicit SignatureString(std::string_view s): root_(dynstr_internal::build_root(s)) {}
 int size() const { return root_ == 0 ? 0 : dynstr_internal::sig_table().sig[root_].len; }
 bool empty() const { return root_ == 0; }
 // 根の署名の展開の木の高さ。試作の測定用。
 int height() const { return root_ == 0 ? 0 : dynstr_internal::sig_table().sig[root_].height; }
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
  out.reserve(size());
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
  const int n1= size(), n2= o.size();
  const int l1= len1 < 0 || pos1 + len1 > n1 ? n1 - pos1 : len1;
  const int l2= len2 < 0 || pos2 + len2 > n2 ? n2 - pos2 : len2;
  if(this == &o && pos1 == pos2 && l1 == l2) return 0;
  return dynstr_internal::compare_range(root_, pos1, l1, o.root_, pos2, l2);
 }
 // [pos1, pos1 + len1) と o の全体の大小。
 int compare(int pos1, int len1, const SignatureString &o) const { return compare(pos1, len1, o, 0, o.size()); }
 // [i, size()) と o の [j, size()) の LCP。
 int lcp(int i, const SignatureString &o, int j) const {
  const int lim= std::min(size() - i, o.size() - j);
  if(this == &o && i == j) return lim;
  return dynstr_internal::lcp_range(root_, i, o.root_, j, lim);
 }
 // 自分の接尾辞 i と j の LCP。
 int lcp(int i, int j) const { return lcp(i, *this, j); }

 // ──── PersistentString と同じ口 ────
 // 位置 pos から len 文字 (len を省くか、pos + len が末尾を超えるときは末尾まで)。
 SignatureString substr(int pos, int len= -1) const {
  const int n= size();
  if(len < 0 || pos + len > n) len= n - pos;
  if(len <= 0) return SignatureString();
  if(pos == 0 && len == n) return *this;
  const int before= dynstr_internal::split_left(root_, pos + len);
  return of(dynstr_internal::split_right(before, pos));
 }
 // s を末尾につなぐ。版を共有するので、どれも O(高さ)。
 SignatureString &operator+=(const SignatureString &rhs) {
  root_= dynstr_internal::concat_roots(root_, rhs.root_);
  return *this;
 }
 SignatureString &operator+=(std::string_view rhs) { return *this+= SignatureString(rhs); }
 friend SignatureString operator+(const SignatureString &a, const SignatureString &b) { return of(dynstr_internal::concat_roots(a.root_, b.root_)); }
 friend SignatureString operator+(const SignatureString &a, std::string_view b) { return of(dynstr_internal::concat_roots(a.root_, dynstr_internal::build_root(b))); }
 friend SignatureString operator+(std::string_view a, const SignatureString &b) { return of(dynstr_internal::concat_roots(dynstr_internal::build_root(a), b.root_)); }
 // 位置 pos に x を挿む (0 <= pos <= size)。
 SignatureString &insert(int pos, const SignatureString &x) {
  int l, r;
  dynstr_internal::split_root(root_, pos, l, r);
  root_= dynstr_internal::concat_roots(dynstr_internal::concat_roots(l, x.root_), r);
  return *this;
 }
 SignatureString &insert(int pos, std::string_view x) { return insert(pos, SignatureString(x)); }
 // 位置 pos から len 文字を消す (len が末尾を超えるときは末尾まで)。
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
 // どちらも size() >= 1 のときだけ使う。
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
 // 先頭の k 文字だけ残す (k が大きさ以上なら何もしない)。切って捨てる側は組まない。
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

 // 署名の根の番号。試作の測定用。
 int root() const { return root_; }
 private:
 static SignatureString of(int rt) {
  SignatureString s;
  s.root_= rt;
  return s;
 }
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
 int root_= 0;
};
