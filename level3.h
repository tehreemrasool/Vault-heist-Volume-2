#pragma once
#include <string>
#include "wgraph.h"
using std::string;

// ---------------- 3.1 Kruskal ----------------
struct KruskalStep
{
    int edgeId;
    int rootU;      
    int rootV;       
    bool accepted;   
    int totalWeight; 
    int components;  
};
class KruskalRun
{
    KruskalStep* steps; int stepCount;
    int* sorted;        int sortedCount;
    int* mst;           int mstCount;
    int total;
    bool isSpanning;

    static bool before(const WGraph& g, int a, int b);
    void clear();
    void mergeSort(const WGraph& g);
public:
    KruskalRun();
    ~KruskalRun();
    KruskalRun(const KruskalRun&) = delete;
    KruskalRun& operator=(const KruskalRun&) = delete;

    void run(const WGraph& g);

    int sortedEdgeCount() const { return sortedCount; }
    int sortedEdge(int i) const { return sorted[i]; }
    int stepTotal() const { return stepCount; }
    const KruskalStep& step(int i) const { return steps[i]; }
    int mstEdgeCount() const { return mstCount; }
    int mstEdge(int i) const { return mst[i]; }
    int totalWeight() const { return total; }
    bool spanning() const { return isSpanning; }
};

// ---------------- 3.2 Prim ----------------
struct PrimStep
{
    int edgeId;     
    int fromVertex; 
    int newVertex;  
    int weight;     
    int totalWeight;
};

class PrimRun
{
    PrimStep* steps; int stepCount;
    int* mst;        int mstCount;
    int total;
    int reached;
    bool isSpanning;

    void clear();
public:
    PrimRun();
    ~PrimRun();
    PrimRun(const PrimRun&) = delete;
    PrimRun& operator=(const PrimRun&) = delete;

    bool run(const WGraph& g, int start);
    static int frontierEdges(const WGraph& g, const bool* inTree, int* out);

    int stepTotal() const { return stepCount; }
    const PrimStep& step(int i) const { return steps[i]; }
    int mstEdgeCount() const { return mstCount; }
    int mstEdge(int i) const { return mst[i]; }
    int totalWeight() const { return total; }
    int reachedCount() const { return reached; }
    bool spanning() const { return isSpanning; }
};

class Validator
{
public:
    static int componentCount(const WGraph& g);
    static bool isConnected(const WGraph& g);
    static bool validateSpanningTree(const WGraph& g, const int* ids, int count, int reportedTotal, string& why);
    static bool kruskalStepsSorted(const WGraph& g, const KruskalRun& r);
    static bool kruskalMatchesPrim(const KruskalRun& k, const PrimRun& p);
    static bool kruskalPickValid(const WGraph& g, const bool* processed, int edgeId);                 
    static bool kruskalDecisionCorrect(const WGraph& g, UnionFind& uf, int edgeId, bool playerAccepts);
    static bool primPickValid(const WGraph& g, const bool* inTree, int edgeId);                        
};