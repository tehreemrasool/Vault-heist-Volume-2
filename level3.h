#pragma once
// Level 3 backend: 3.1 Kruskal (+Union-Find) and 3.2 Prim, plus the Validator. NO SFML.
#include <string>
#include "wgraph.h"
using std::string;

// ---------------- 3.1 Kruskal ----------------
struct KruskalStep
{
    int edgeId;
    int rootU;        // Union-Find root of u BEFORE the decision
    int rootV;        // Union-Find root of v BEFORE the decision
    bool accepted;    // true if the roots differed
    int totalWeight;  // MST weight so far
    int components;   // components left AFTER this step
};

// Stops once V-1 edges are accepted. Disconnected graph -> spanning FOREST (spanning() == false).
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
    int edgeId;       // -1 for the start vertex
    int fromVertex;   // tree vertex the edge leaves (-1 for start)
    int newVertex;    // vertex added to the tree
    int weight;       // 0 for start
    int totalWeight;
};

// Lazy-deletion Prim with a binary heap. Disconnected graph -> covers only the start's component.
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
    // Edges with exactly ONE endpoint in the tree (for the state panel). 'out' needs g.edgeCount() slots.
    static int frontierEdges(const WGraph& g, const bool* inTree, int* out);

    int stepTotal() const { return stepCount; }
    const PrimStep& step(int i) const { return steps[i]; }
    int mstEdgeCount() const { return mstCount; }
    int mstEdge(int i) const { return mst[i]; }
    int totalWeight() const { return total; }
    int reachedCount() const { return reached; }
    bool spanning() const { return isSpanning; }
};

// ---------------- Validator (independent of the algorithms and of the GUI) ----------------
class Validator
{
public:
    static int componentCount(const WGraph& g);
    static bool isConnected(const WGraph& g);
    // V-1 edges (or V-components for a forest), no duplicates, acyclic, total matches. 'why' explains a failure.
    static bool validateSpanningTree(const WGraph& g, const int* ids, int count, int reportedTotal, string& why);
    static bool kruskalStepsSorted(const WGraph& g, const KruskalRun& r);
    static bool kruskalMatchesPrim(const KruskalRun& k, const PrimRun& p);

    // Player decisions
    static bool kruskalPickValid(const WGraph& g, const bool* processed, int edgeId);                  // tied-cheapest unprocessed edge
    static bool kruskalDecisionCorrect(const WGraph& g, UnionFind& uf, int edgeId, bool playerAccepts); // accept iff different components
    static bool primPickValid(const WGraph& g, const bool* inTree, int edgeId);                        // tied-cheapest crossing edge
};