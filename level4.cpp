#include "level4.h"

namespace
{
    // mark: 0 unseen, 1 on current DFS path, 2 finished
    bool dfsCycle(const WGraph& g, int u, int* mark)
    {
        mark[u] = 1;
        for (const WAdjNode* n = g.neighbors(u); n != nullptr; n = n->next)
        {
            if (mark[n->to] == 1) return true;
            if (mark[n->to] == 0 && dfsCycle(g, n->to, mark)) return true;
        }
        mark[u] = 2;
        return false;
    }
}

// ======================= Kahn =======================
TopoRun::TopoRun() : V(0), order(nullptr), orderCount_(0), queueAfter(nullptr), finalIndeg(nullptr), dag(false) {}
TopoRun::~TopoRun() { clear(); }

void TopoRun::clear()
{
    delete[] order; delete[] queueAfter; delete[] finalIndeg;
    order = nullptr; queueAfter = nullptr; finalIndeg = nullptr;
    orderCount_ = 0; V = 0; dag = false;
}

void TopoRun::indegrees(const WGraph& g, int* out)
{
    int V = g.vertexCount();
    for (int i = 0; i < V; i++) out[i] = 0;
    for (int u = 0; u < V; u++)
        for (const WAdjNode* n = g.neighbors(u); n != nullptr; n = n->next)
            out[n->to]++;
}

bool TopoRun::run(const WGraph& g)
{
    clear();
    for (int i = 0; i < g.edgeCount(); i++)
        if (!g.edge(i).directed) return false;

    V = g.vertexCount();
    int n = V > 0 ? V : 1;
    order = new int[n];
    queueAfter = new int[n];
    finalIndeg = new int[n];
    int* indeg = new int[n];
    int* q = new int[n];                  // every vertex is enqueued at most once

    indegrees(g, indeg);
    int head = 0, tail = 0;
    for (int v = 0; v < V; v++)
        if (indeg[v] == 0) q[tail++] = v;

    while (head < tail)
    {
        int u = q[head++];
        for (const WAdjNode* e = g.neighbors(u); e != nullptr; e = e->next)
            if (--indeg[e->to] == 0) q[tail++] = e->to;
        order[orderCount_] = u;
        queueAfter[orderCount_] = tail - head;
        orderCount_++;
    }
    for (int v = 0; v < V; v++) finalIndeg[v] = indeg[v];
    dag = (orderCount_ == V);

    delete[] indeg; delete[] q;
    return true;
}

// ======================= Bipartite BFS =======================
BipartiteRun::BipartiteRun() : V(0), steps(nullptr), stepCount(0), color(nullptr), parent(nullptr),
depth(nullptr), cycle(nullptr), cycleLen(0), bip(true) {
}
BipartiteRun::~BipartiteRun() { clear(); }

void BipartiteRun::clear()
{
    delete[] steps; delete[] color; delete[] parent; delete[] depth; delete[] cycle;
    steps = nullptr; color = nullptr; parent = nullptr; depth = nullptr; cycle = nullptr;
    stepCount = 0; cycleLen = 0; V = 0; bip = true;
}

// u and v are adjacent with the same colour. In a BFS tree that means equal depth, so
// u -> ... -> lca <- ... <- v plus the edge (v,u) is an odd cycle.
void BipartiteRun::buildCycle(int u, int v)
{
    int a = u, b = v;
    while (depth[a] > depth[b]) a = parent[a];
    while (depth[b] > depth[a]) b = parent[b];
    while (a != b) { a = parent[a]; b = parent[b]; }
    int lca = a;

    cycleLen = 0;
    int x = u;
    while (x != lca) { cycle[cycleLen++] = x; x = parent[x]; }
    cycle[cycleLen++] = lca;
    int start = cycleLen;
    x = v;
    while (x != lca) { cycle[cycleLen++] = x; x = parent[x]; }
    for (int i = start, j = cycleLen - 1; i < j; i++, j--)      // reverse the v side
    {
        int t = cycle[i]; cycle[i] = cycle[j]; cycle[j] = t;
    }
}

void BipartiteRun::run(const WGraph& g)
{
    clear();
    V = g.vertexCount();
    int n = V > 0 ? V : 1;
    steps = new BipartiteStep[n + 1];     // V colourings + at most one conflict
    color = new int[n];
    parent = new int[n];
    depth = new int[n];
    cycle = new int[n];
    int* q = new int[n];
    for (int i = 0; i < V; i++) { color[i] = -1; parent[i] = -1; depth[i] = 0; }

    int head = 0, tail = 0;
    for (int s = 0; s < V; s++)
    {
        if (color[s] != -1) continue;
        color[s] = 0; parent[s] = -1; depth[s] = 0;
        BipartiteStep st0; st0.vertex = s; st0.from = -1; st0.color = 0; st0.conflict = false; st0.other = -1;
        steps[stepCount++] = st0;
        q[tail++] = s;

        while (head < tail)
        {
            int u = q[head++];
            for (const WAdjNode* e = g.neighbors(u); e != nullptr; e = e->next)
            {
                int v = e->to;
                if (color[v] == -1)
                {
                    color[v] = 1 - color[u]; parent[v] = u; depth[v] = depth[u] + 1;
                    q[tail++] = v;
                    BipartiteStep st; st.vertex = v; st.from = u; st.color = color[v]; st.conflict = false; st.other = -1;
                    steps[stepCount++] = st;
                }
                else if (color[v] == color[u])
                {
                    BipartiteStep st; st.vertex = u; st.from = -1; st.color = color[u]; st.conflict = true; st.other = v;
                    steps[stepCount++] = st;
                    bip = false;
                    buildCycle(u, v);
                    delete[] q;
                    return;
                }
            }
        }
    }
    delete[] q;
}

// ======================= GraphValidator =======================
bool GraphValidator::hasDirectedCycle(const WGraph& g)
{
    int V = g.vertexCount();
    int* mark = new int[V > 0 ? V : 1];
    for (int i = 0; i < V; i++) mark[i] = 0;
    bool found = false;
    for (int i = 0; i < V && !found; i++)
        if (mark[i] == 0 && dfsCycle(g, i, mark)) found = true;
    delete[] mark;
    return found;
}

bool GraphValidator::validateTopoOrder(const WGraph& g, const int* order, int count, string& why)
{
    int V = g.vertexCount();
    if (count != V) { why = "order has " + std::to_string(count) + " vertices, expected " + std::to_string(V); return false; }
    int* pos = new int[V > 0 ? V : 1];
    for (int i = 0; i < V; i++) pos[i] = -1;
    bool ok = true;
    for (int i = 0; i < count && ok; i++)
    {
        int v = order[i];
        if (v < 0 || v >= V) { why = "vertex id out of range"; ok = false; }
        else if (pos[v] != -1) { why = "vertex " + g.label(v) + " appears twice"; ok = false; }
        else pos[v] = i;
    }
    for (int i = 0; i < g.edgeCount() && ok; i++)
    {
        const WEdge& e = g.edge(i);
        if (pos[e.u] > pos[e.v])
        {
            why = "edge " + g.label(e.u) + "->" + g.label(e.v) + " goes backwards";
            ok = false;
        }
    }
    delete[] pos;
    if (ok) why = "ok";
    return ok;
}

bool GraphValidator::topoMatchesCycleCheck(const WGraph& g, const TopoRun& r)
{
    return r.isDag() == !hasDirectedCycle(g);
}

bool GraphValidator::topoPickValid(const WGraph& g, const bool* removed, int v)
{
    if (v < 0 || v >= g.vertexCount() || removed[v]) return false;
    for (int i = 0; i < g.edgeCount(); i++)
        if (g.edge(i).v == v && !removed[g.edge(i).u]) return false;
    return true;
}

bool GraphValidator::validateColoring(const WGraph& g, const int* color, string& why)
{
    for (int v = 0; v < g.vertexCount(); v++)
        if (color[v] != 0 && color[v] != 1) { why = "vertex " + g.label(v) + " has no valid colour"; return false; }
    for (int i = 0; i < g.edgeCount(); i++)
    {
        const WEdge& e = g.edge(i);
        if (color[e.u] == color[e.v])
        {
            why = "edge " + g.label(e.u) + "-" + g.label(e.v) + " joins two same-coloured vertices";
            return false;
        }
    }
    why = "ok";
    return true;
}

bool GraphValidator::validateOddCycle(const WGraph& g, const int* cycle, int len, string& why)
{
    if (len < 3 || len % 2 == 0) { why = "cycle length " + std::to_string(len) + " is not odd"; return false; }
    int V = g.vertexCount();
    bool* seen = new bool[V > 0 ? V : 1];
    for (int i = 0; i < V; i++) seen[i] = false;
    bool ok = true;
    for (int i = 0; i < len && ok; i++)
    {
        int a = cycle[i], b = cycle[(i + 1) % len];
        if (a < 0 || a >= V || b < 0 || b >= V) { why = "vertex id out of range"; ok = false; }
        else if (seen[a]) { why = "vertex repeated in cycle"; ok = false; }
        else if (!g.hasEdge(a, b)) { why = "no street between " + g.label(a) + " and " + g.label(b); ok = false; }
        else seen[a] = true;
    }
    delete[] seen;
    if (ok) why = "ok";
    return ok;
}

int GraphValidator::colourClash(const WGraph& g, const int* color, int v, int c)
{
    for (const WAdjNode* n = g.neighbors(v); n != nullptr; n = n->next)
        if (color[n->to] == c) return n->to;
    return -1;
}