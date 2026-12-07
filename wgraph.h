#pragma once
#include <string>
using std::string;

struct WEdge
{
    int id;
    int u;          
    int v;          
    int weight;
    int capacity;   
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
    bool unite(int a, int b);       
    bool connected(int a, int b) { return find(a) == find(b); }
    int components() const { return comps; }
};

struct LevelInfo
{
    string level;         
    string title;
    string algorithm;     
    string mission;
    int startVertex;      
    int expectedWeight;   
    int expectedEdgeCount;
    int expectedFlag;     
    LevelInfo() : startVertex(0), expectedWeight(0), expectedEdgeCount(0), expectedFlag(-1) {}
};

class LevelLoader
{
public:
    static WGraph* load(const string& path, LevelInfo& info, string& error);
    static WGraph* load(const string& path, LevelInfo& info, string& error, int mapIndex, int& mapCount);
};