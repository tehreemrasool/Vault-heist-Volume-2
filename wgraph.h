#pragma once
// Shared weighted-graph foundation for Levels 3 and 4. NO SFML, NO STL containers (std::string only).
#include <string>
using std::string;

// ---------- Graph (PDF 4.3: Vertex {id,label,x,y}, Edge {id,from,to,weight,capacity,directed}) ----------
struct WEdge
{
    int id;
    int u;          // "from"
    int v;          // "to"
    int weight;
    int capacity;   // only used by max-flow; 0 here
    bool directed;
};

struct WAdjNode
{
    int to;
    int weight;
    int edgeId;
    WAdjNode* next;
};

class WGraph
{
    int V, E, maxE;
    string* labels;
    float* px;
    float* py;
    WEdge* edgeArr;
    WAdjNode** adj;

    void push(int from, int to, int w, int id);
public:
    WGraph(int vertices, int maxEdges);
    ~WGraph();
    WGraph(const WGraph&) = delete;
    WGraph& operator=(const WGraph&) = delete;

    void setVertex(int id, const string& label, float x, float y);
    // Returns new edge id, or -1 if invalid / duplicate / full. Undirected edges go in BOTH adjacency lists.
    int addEdge(int u, int v, int weight, bool directed = false, int capacity = 0);
    bool hasEdge(int u, int v) const;

    int vertexCount() const { return V; }
    int edgeCount() const { return E; }
    const WEdge& edge(int id) const { return edgeArr[id]; }
    const string& label(int id) const { return labels[id]; }
    float x(int id) const { return px[id]; }
    float y(int id) const { return py[id]; }
    const WAdjNode* neighbors(int v) const { return adj[v]; }
    int otherEnd(int edgeId, int from) const { return edgeArr[edgeId].u == from ? edgeArr[edgeId].v : edgeArr[edgeId].u; }
};

// ---------- Union-Find (union by rank + path halving) ----------
class UnionFind
{
    int n;
    int* parent;
    int* rnk;
    int comps;
public:
    UnionFind(int size);
    ~UnionFind();
    UnionFind(const UnionFind&) = delete;
    UnionFind& operator=(const UnionFind&) = delete;

    int find(int x);
    bool unite(int a, int b);          // true = two different sets merged (edge accepted)
    bool connected(int a, int b) { return find(a) == find(b); }
    int components() const { return comps; }
};

// ---------- JSON level loading ----------
struct LevelInfo
{
    string level;            // "3.1"
    string title;
    string algorithm;        // "kruskal" / "prim"
    string mission;
    int startVertex;         // Prim start
    int expectedWeight;      // reference MST weight
    int expectedEdgeCount;   // V-1
    int expectedFlag;        // Level 4: 1 = true, 0 = false, -1 = not given
    LevelInfo() : startVertex(0), expectedWeight(0), expectedEdgeCount(0), expectedFlag(-1) {}
};

class LevelLoader
{
public:
    // Caller owns (deletes) the returned graph. nullptr + error text on failure.
    static WGraph* load(const string& path, LevelInfo& info, string& error);
    static WGraph* load(const string& path, LevelInfo& info, string& error, int mapIndex, int& mapCount);
};