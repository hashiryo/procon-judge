// Library Checker の graph/st_numbering の C++ 最速の提出 (2026-12-02 時点)
// https://judge.yosupo.jp/submission/262729 (Nachia、ケースの最大 34 ms、28 ケース) の写し。
// 一覧の全体の最速もこの提出 (2 番目は cpp の 404721、35 ms)。
// 方式: block-cut tree の st パスで頂点を並べる st ナンバリング (O(N + M))。
// 元のソースは自前の FastIO (1<<17 の buffer と自前の整数の解析) を持つ 1 ファイルで、
// x86 に依存する所は無い。変えた所は 2 つで、`#define PROBLEM` の行を落とし、
// 入出力を pj.hpp の must_scan (scanf) と print_all にした (I/O の namespace は落とした)。
#include "pj.hpp"
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

namespace nachia{

template<class Elem>
class CsrArray{
public:
    struct ListRange{
        using iterator = typename std::vector<Elem>::iterator;
        iterator begi, endi;
        iterator begin() const { return begi; }
        iterator end() const { return endi; }
        int size() const { return (int)std::distance(begi, endi); }
        Elem& operator[](int i) const { return begi[i]; }
    };
    struct ConstListRange{
        using iterator = typename std::vector<Elem>::const_iterator;
        iterator begi, endi;
        iterator begin() const { return begi; }
        iterator end() const { return endi; }
        int size() const { return (int)std::distance(begi, endi); }
        const Elem& operator[](int i) const { return begi[i]; }
    };
private:
    int m_n;
    std::vector<Elem> m_list;
    std::vector<int> m_pos;
public:
    CsrArray() : m_n(0), m_list(), m_pos() {}
    static CsrArray Construct(int n, std::vector<std::pair<int, Elem>> items){
        CsrArray res;
        res.m_n = n;
        std::vector<int> buf(n+1, 0);
        for(auto& [u,v] : items){ ++buf[u]; }
        for(int i=1; i<=n; i++) buf[i] += buf[i-1];
        res.m_list.resize(buf[n]);
        for(int i=(int)items.size()-1; i>=0; i--){
            res.m_list[--buf[items[i].first]] = std::move(items[i].second);
        }
        res.m_pos = std::move(buf);
        return res;
    }
    static CsrArray FromRaw(std::vector<Elem> list, std::vector<int> pos){
        CsrArray res;
        res.m_n = pos.size() - 1;
        res.m_list = std::move(list);
        res.m_pos = std::move(pos);
        return res;
    }
    ListRange operator[](int u) { return ListRange{ m_list.begin() + m_pos[u], m_list.begin() + m_pos[u+1] }; }
    ConstListRange operator[](int u) const { return ConstListRange{ m_list.begin() + m_pos[u], m_list.begin() + m_pos[u+1] }; }
    int size() const { return m_n; }
    int fullSize() const { return (int)m_list.size(); }
};

} // namespace nachia

namespace nachia{


struct Graph {
public:
    struct Edge{
        int from, to;
        void reverse(){ std::swap(from, to); }
        int xorval() const { return from ^ to; }
    };
    Graph() : m_n(0), m_e(0), m_isUndir(false) {}
    explicit Graph(int n, bool undirected = false, int m = 0) : m_n(n), m_e(m), m_isUndir(undirected) {}
    explicit Graph(int n, const std::vector<std::pair<int, int>>& edges, int undirected = false) : m_n(n), m_isUndir(undirected){
        m_e.resize(edges.size());
        for(std::size_t i=0; i<edges.size(); i++) m_e[i] = { edges[i].first, edges[i].second };
    }
    template<class Cin>
    static Graph Input(Cin& cin, int n, bool undirected, int m, int offset = 0){
        Graph res(n, undirected, m);
        for(int i=0; i<m; i++){
            int u, v; cin >> u >> v;
            res[i].from = u - offset;
            res[i].to = v - offset;
        }
        return res;
    }
    int numVertices() const noexcept { return m_n; }
    int numEdges() const noexcept { return int(m_e.size()); }
    int addNode() noexcept { return m_n++; }
    int addEdge(int from, int to){ m_e.push_back({ from, to }); return numEdges() - 1; }
    Edge& operator[](int ei) noexcept { return m_e[ei]; }
    const Edge& operator[](int ei) const noexcept { return m_e[ei]; }
    Edge& at(int ei) { return m_e.at(ei); }
    const Edge& at(int ei) const { return m_e.at(ei); }
    auto begin(){ return m_e.begin(); }
    auto end(){ return m_e.end(); }
    auto begin() const { return m_e.begin(); }
    auto end() const { return m_e.end(); }
    bool isUndirected() const noexcept { return m_isUndir; }
    void reverseEdges() noexcept { for(auto& e : m_e) e.reverse(); }
    void contract(int newV, const std::vector<int>& mapping){
        assert(numVertices() == int(mapping.size()));
        for(int i=0; i<numVertices(); i++) assert(0 <= mapping[i] && mapping[i] < newV);
        for(auto& e : m_e){ e.from = mapping[e.from]; e.to = mapping[e.to]; }
        m_n = newV;
    }
    std::vector<Graph> induce(int num, const std::vector<int>& mapping) const {
        int n = numVertices();
        assert(n == int(mapping.size()));
        for(int i=0; i<n; i++) assert(-1 <= mapping[i] && mapping[i] < num);
        std::vector<int> indexV(n), newV(num);
        for(int i=0; i<n; i++) if(mapping[i] >= 0) indexV[i] = newV[mapping[i]]++;
        std::vector<Graph> res; res.reserve(num);
        for(int i=0; i<num; i++) res.emplace_back(newV[i], isUndirected());
        for(auto e : m_e) if(mapping[e.from] == mapping[e.to] && mapping[e.to] >= 0) res[mapping[e.to]].addEdge(indexV[e.from], indexV[e.to]);
        return res;
    }
    CsrArray<int> getEdgeIndexArray(bool undirected) const {
        std::vector<std::pair<int, int>> src;
        src.reserve(numEdges() * (undirected ? 2 : 1));
        for(int i=0; i<numEdges(); i++){
            auto e = operator[](i);
            src.emplace_back(e.from, i);
            if(undirected) src.emplace_back(e.to, i);
        }
        return CsrArray<int>::Construct(numVertices(), src);
    }
    CsrArray<int> getEdgeIndexArray() const { return getEdgeIndexArray(isUndirected()); }
    CsrArray<int> getAdjacencyArray(bool undirected) const {
        std::vector<std::pair<int, int>> src;
        src.reserve(numEdges() * (undirected ? 2 : 1));
        for(auto e : m_e){
            src.emplace_back(e.from, e.to);
            if(undirected) src.emplace_back(e.to, e.from);
        }
        return CsrArray<int>::Construct(numVertices(), src);
    }
    CsrArray<int> getAdjacencyArray() const { return getAdjacencyArray(isUndirected()); }
private:
    int m_n;
    std::vector<Edge> m_e;
    bool m_isUndir;
};

} // namespace nachia

namespace nachia{

struct DfsTree{
    std::vector<int> dfsOrd;
    std::vector<int> parent;

    template<bool OutOrd>
    static DfsTree Construct(const CsrArray<int>& adj, int root = 0){
        DfsTree res;
        int n = adj.size();
        res.dfsOrd.resize(n);
        int Oi = 0;
        std::vector<int> eid(n, 0), parent(n, -2);
        for(int s=root; Oi<n; s == n-1 ? s=0 : ++s) if(parent[s] == -2){
            int p = s;
            parent[p] = -1;
            while(0 <= p){
                if(eid[p] == (OutOrd ? (int)adj[p].size() : 0)) res.dfsOrd[Oi++] = p;
                if(eid[p] == (int)adj[p].size()){ p = parent[p]; continue; }
                int nx = adj[p][eid[p]++];
                if(parent[nx] != -2) continue;
                parent[nx] = p;
                p = nx;
            }
            s++; if(s == n) s=0;
        }
        res.parent = std::move(parent);
        return res;
    }
    template<bool OutOrd>
    static DfsTree Construct(const Graph& g, int root = 0){ return Construct<OutOrd>(g.getAdjacencyArray(), root); }
};

} // namespace nachia

namespace nachia{

std::vector<int> STNumbering(const Graph& graph, int s, int t){
    int n = graph.numVertices();
    auto adj = graph.getAdjacencyArray(true);
    std::vector<int> par(n, -1);
    std::vector<int> dfs(n, -1);
    std::vector<int> lowpt(n, n);
    std::vector<int> ord(n);
    int dfsi = 2;
    ord[0] = s; dfs[s] = 0;
    ord[1] = t; dfs[t] = 1;
    par[t] = s; lowpt[t] = 0;
    bool reach = false;
    {
        std::vector<int> ei(n, 0);
        int v = t;
        while(v != s){
            if(ei[v] == adj[v].size()){
                int w = v; v = par[w];
                if(v < 0) break;
                if(lowpt[w] < lowpt[v]) lowpt[v] = lowpt[w];
                continue;
            }
            int w = adj[v][ei[v]++];
            if(w == s) reach = true;
            if(dfs[w] < 0){
                ord[dfsi] = w; lowpt[w] = dfs[w] = dfsi++;
                par[w] = v; v = w;
                continue;
            }
            if(dfs[w] >= dfs[v]) continue;
            if(dfs[w] < lowpt[v]) lowpt[v] = dfs[w];
        }
    }
    if(!reach) return {};
    if(dfsi != n) return {};
    std::vector<int> sign(n, 1);
    std::vector<int> xl(n), xr(n);
    for(int i=0; i<n; i++) xl[i] = xr[i] = i;
    for(int w : ord) if(w != s){
        int v = par[w];
        if(w != t && lowpt[w] == dfs[v]) return {};
        if(sign[ord[lowpt[w]]] == 1){
            int vr = xr[v];
            xl[w] = v; xr[w] = vr;
            xl[vr] = w; xr[v] = w;
            sign[v] = -1;
        } else {
            int vl = xl[v];
            xl[w] = vl; xr[w] = v;
            xl[v] = w; xr[vl] = w;
            sign[v] = 1;
        }
    }
    dfs[0] = s;
    for(int i=1; i<n; i++) dfs[i] = xr[dfs[i-1]];
    for(int i=0; i<n; i++) par[dfs[i]] = i;
    return par;
}

} // namespace nachia

int main() {
  int T;
  must_scan(scanf("%d", &T), 1);
  for (int ti = 0; ti < T; ++ti) {
    int N, M, s, t;
    must_scan(scanf("%d %d %d %d", &N, &M, &s, &t), 4);
    nachia::Graph graph(N, true);
    for (int i = 0; i < M; ++i) {
      int u, v;
      must_scan(scanf("%d %d", &u, &v), 2);
      graph.addEdge(u, v);
    }
    auto st = nachia::STNumbering(graph, s, t);
    if (st.empty()) {
      fputs("No\n", stdout);
    } else {
      fputs("Yes\n", stdout);
      vector<int> p(st.begin(), st.end());
      print_all(p, ' ');
    }
  }
  return 0;
}
