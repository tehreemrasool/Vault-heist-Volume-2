#pragma once
#include <string>
#include "wgraph.h"
using std::string;

// ---------------- 4.1 Kahn ----------------
class TopoRun
{
    int V;
    int* order;       
    int orderCount_;
    int* queueAfter;  
    int* finalIndeg;  
    bool dag;

    void clear();
public:
    TopoRun();
    ~TopoRun();
    TopoRun(const TopoRun&) = delete;
    TopoRun& operator=(const TopoRun&) = delete;

    bool run(const WGraph& g);
    static void indegrees(const WGraph& g, int* out);  

    int orderCount() const { return orderCount_; }
    int orderAt(int i) const { return order[i]; }
    int queueAfterAt(int i) const { return queueAfter[i]; }
    int finalIndegree(int v) const { return finalIndeg[v]; }
    bool isDag() const { return dag; }                  
    int stuckCount() const { return V - orderCount_; }
};

// ---------------- 4.2----------------
struct BipartiteStep
{
    int vertex;   
    int from;        
    int color;       
    bool conflict;   
    int other;       
};

class BipartiteRun
{
    int V;
    BipartiteStep* steps; int stepCount;
    int* color;           
    int* parent;
    int* depth;
    int* cycle;         
    int cycleLen;   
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

class GraphValidator
{
public:
    static bool hasDirectedCycle(const WGraph& g);                    
    static bool validateTopoOrder(const WGraph& g, const int* order, int count, string& why);
    static bool topoMatchesCycleCheck(const WGraph& g, const TopoRun& r);
    static bool topoPickValid(const WGraph& g, const bool* removed, int v);  
    static bool validateColoring(const WGraph& g, const int* color, string& why);
    static bool validateOddCycle(const WGraph& g, const int* cycle, int len, string& why);
    static int colourClash(const WGraph& g, const int* color, int v, int c); 
};