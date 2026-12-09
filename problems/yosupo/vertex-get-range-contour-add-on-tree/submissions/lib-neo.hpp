#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/PlusTimes.hpp"
#include "neo/base/core/algebra/monoid/Additive.hpp"
#include "neo/base/ds/tree/ContourAdd.hpp"

// NeoLibrary の ContourAdd (neo/base/ds/tree/ContourAdd.hpp)。値は long long の和の群。
// 初めの値は構築 (計測区間の外) で型に持たせる。
struct Solver {
 using I64= monoid::Additive<PlusTimes<long long>>;
 const vector<array<i64, 5>>& queries;
 ContourAdd<I64> ca;
 vector<i64> ans;

 Solver(int n, const vector<i64>& a, const vector<pair<int, int>>& edges,
        const vector<array<i64, 5>>& qs)
     : queries(qs), ca(n, edges, a) {}

 void run() {
  ans.clear();
  ans.reserve(queries.size());
  for(const auto& e: queries) {
   if(e[0] == 0) ca.add((int)e[1], (int)e[2], (int)e[3], e[4]);
   else ans.push_back(ca.get((int)e[1]));
  }
 }

 const vector<i64>& answers() const { return ans; }
};
