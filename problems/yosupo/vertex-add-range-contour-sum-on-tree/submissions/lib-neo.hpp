#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/PlusTimes.hpp"
#include "neo/base/core/algebra/monoid/Additive.hpp"
#include "neo/base/ds/tree/ContourSum.hpp"

// NeoLibrary の ContourSum (neo/base/ds/tree/ContourSum.hpp)。値は long long の和の群。
// ハーネスは辺を (eu, ev) の 2 本で渡すので、構築 (計測区間の外) で (u, v) の列に直す。
struct Solver {
 using I64= monoid::Additive<PlusTimes<long long>>;
 const vector<array<i64, 4>>& queries;
 ContourSum<I64> cs;
 vector<i64> ans;

 static vector<pair<int, int>> edge_pairs(const vector<int>& eu, const vector<int>& ev) {
  vector<pair<int, int>> es(eu.size());
  for(size_t i= 0; i < es.size(); ++i) es[i]= {eu[i], ev[i]};
  return es;
 }
 Solver(int n, const vector<i64>& a, const vector<int>& eu, const vector<int>& ev,
        const vector<array<i64, 4>>& qs)
     : queries(qs), cs(n, edge_pairs(eu, ev), a) {}

 void run() {
  ans.clear();
  ans.reserve(queries.size());
  for(const auto& e: queries) {
   if(e[0] == 0) cs.add((int)e[1], e[2]);
   else ans.push_back(cs.sum((int)e[1], (int)e[2], (int)e[3]));
  }
 }

 const vector<i64>& answers() const { return ans; }
};
