#include <vector>
#include "_shared/dyntree/io.hpp"
#include "_shared/old-neo/RandomizedOnlineDynamicConnectivity.hpp"

// NeoLibrary の 2026-12-29 までの RandomizedOnlineDynamicConnectivity (_shared/old-neo に写し) を使う提出。全域森を LinkCutTree で持ち、非木辺ごとに
// 振った 64 bit の乱数の xor で、木の辺を切ったときの代わりの辺の有無を判定する。
// 同じ問題の lib-neo-online.cpp は OnlineDynamicConnectivity (段つき ETT、最悪 O(log^2 N) 償却) を使う。
// こちらは乱数の xor で代わりの辺を探す分だけ速いが、正しさは確率 1 - 2^-64 ほどで、最悪計算量の保証は無い。
// M は足し算の可換群なので、頂点への加算は get して足して set する。
struct SumG {
 using T = long long;
 using commute = void;
 static T ti() { return 0; }
 static T op(T a, T b) { return a + b; }
 static T inv(T a) { return -a; }
};

int main() {
 FastIn in;
 FastOut out;
 int n = in.read_int(), q = in.read_int();
 old_neo::RandomizedOnlineDynamicConnectivity<SumG> f(n);
 for (int i = 0; i < n; ++i) f.set(i, (long long)in.read_u64());
 for (int i = 0; i < q; ++i) {
  unsigned t = in.read_u32(), u = in.read_u32();
  if (t == 0) f.link(u, in.read_u32());
  else if (t == 1) f.cut(u, in.read_u32());
  else if (t == 2) f.set(u, f.get(u) + (long long)in.read_u32());
  else out.write_ll(f.prod(u)), out.nl();
 }
}
