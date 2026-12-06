#pragma once
// Level 4 backend: 4.1 Kahn topological sort, 4.2 bipartite BFS two-colouring, GraphValidator.
// NO SFML, NO STL containers.
#include <string>
#include "wgraph.h"
using std::string;

// ---------------- 4.1 Kahn ----------------
// Needs a directed graph. run() returns false if any edge is undirected.
// Zero-indegree vertices start in ascending id order, then newly freed ones join in adjacency order (FIFO).
class TopoRun
{
    int V;
    int* order;       int orderCount_;
    int* queueAfter;  // how many vertices were waiting after each output step
    int* finalIndeg;  // indegree left per vertex at the end (>0 means stuck behind a cycle)
    bool dag;

    void clear();
public:
    TopoRun();
    ~TopoRun();
    TopoRun(const TopoRun&) = delete;
    TopoRun& operator=(const TopoRun&) = delete;

    bool run(const WGraph& g);
    static void indegrees(const WGraph& g, int* out);   // out needs V slots

    int orderCount() const { return orderCount_; }
    int orderAt(int i) const { return order[i]; }
    int queueAfterAt(int i) const { return queueAfter[i]; }
    int finalIndegree(int v) const { return finalIndeg[v]; }
    bool isDag() const { return dag; }                  // all V vertices output
    int stuckCount() const { return V - orderCount_; }
};

// ---------------- 4.2 Bipartite BFS ----------------
struct BipartiteStep
{
    int vertex;      // vertex coloured, or u of the conflicting edge
    int from;        // BFS parent (-1 for a component start / conflict)
    int color;       // colour given (or colour of u on a conflict)
    bool conflict;   // true = edge (vertex, other) joins two same-coloured vertices
    int other;       // v of the conflicting edge (-1 otherwise)
};

// Undirected graph. Colours every component; stops at the first conflict.
class BipartiteRun
{
    int V;
    BipartiteStep* steps; int stepCount;
    int* color;           // -1 = uncoloured, 0 / 1
    int* parent;
    int* depth;
    int* cycle;           int cycleLen;   // odd cycle proof when not bipartite
    bool bip;

    void clear();
    void buildCycle(int u, int v);
public:
    BipartiteRun();
    ~BipartiteRun();
    BipartiteRun(const BipartiteRun&) = delete;
    BipartiteRun& operator=(const BipartiteRun&) = delete;

    void run(const WGraph& g);

    int stepTotal() const { return stepCount; }
    const BipartiteStep& step(int i) const { return steps[i]; }
    bool bipartite() const { return bip; }
    int colorOf(int v) const { return color[v]; }
    const int* colors() const { return color; }
    int cycleLength() const { return cycleLen; }
    int cycleVertex(int i) const { return cycle[i]; }
    const int* cycleVertices() const { return cycle; }
};

// ---------------- Validator (independent of the algorithms and of the GUI) ----------------
class GraphValidator
{
public:
    // Topological order
    static bool hasDirectedCycle(const WGraph& g);                      // DFS, independent of Kahn
    static bool validateTopoOrder(const WGraph& g, const int* order, int count, string& why);
    static bool topoMatchesCycleCheck(const WGraph& g, const TopoRun& r);
    static bool topoPickValid(const WGraph& g, const bool* removed, int v);   // v unremoved with no unremoved in-edge

    // Bipartite
    static bool validateColoring(const WGraph& g, const int* color, string& why);
    static bool validateOddCycle(const WGraph& g, const int* cycle, int len, string& why);
    static int colourClash(const WGraph& g, const int* color, int v, int c);  // neighbour with colour c, or -1
};