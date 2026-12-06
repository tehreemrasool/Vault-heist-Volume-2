#include "level3.h"

// ---------- Hand-written binary min-heap (private to this file; replaces std::priority_queue) ----------
namespace
{
    struct HeapItem { int key; int id; int extra; };   // key = weight, id = edge id, extra = vertex it would add

    class MinHeap
    {
        HeapItem* a;
        int n, cap;
        static bool less(const HeapItem& x, const HeapItem& y) { return x.key < y.key || (x.key == y.key && x.id < y.id); }
    public:
        MinHeap(int capacity) : n(0), cap(capacity) { a = new HeapItem[cap > 0 ? cap : 1]; }
        ~MinHeap() { delete[] a; }
        MinHeap(const MinHeap&) = delete;
        MinHeap& operator=(const MinHeap&) = delete;

        bool push(const HeapItem& it)
        {
            if (n == cap) return false;
            int i = n++;
            a[i] = it;
            while (i > 0)
            {
                int p = (i - 1) / 2;
                if (!less(a[i], a[p])) break;
                HeapItem t = a[i]; a[i] = a[p]; a[p] = t;
                i = p;
            }
            return true;
        }
        bool pop(HeapItem& out)
        {
            if (n == 0) return false;
            out = a[0];
            a[0] = a[--n];
            int i = 0;
            while (true)
            {
                int l = 2 * i + 1, r = l + 1, m = i;
                if (l < n && less(a[l], a[m])) m = l;
                if (r < n && less(a[r], a[m])) m = r;
                if (m == i) break;
                HeapItem t = a[i]; a[i] = a[m]; a[m] = t;
                i = m;
            }
            return true;
        }
    };

    void pushFrontier(const WGraph& g, int v, const bool* inTree, MinHeap& h)
    {
        for (const WAdjNode* n = g.neighbors(v); n != nullptr; n = n->next)
            if (!inTree[n->to])
            {
                HeapItem it; it.key = n->weight; it.id = n->edgeId; it.extra = n->to;
                h.push(it);
            }
    }
}

// ======================= Kruskal =======================
KruskalRun::KruskalRun() : steps(nullptr), stepCount(0), sorted(nullptr), sortedCount(0),
mst(nullptr), mstCount(0), total(0), isSpanning(false) {
}

KruskalRun::~KruskalRun() { clear(); }

void KruskalRun::clear()
{
    delete[] steps; delete[] sorted; delete[] mst;
    steps = nullptr; sorted = nullptr; mst = nullptr;
    stepCount = sortedCount = mstCount = 0; total = 0; isSpanning = false;
}

bool KruskalRun::before(const WGraph& g, int a, int b)
{
    int wa = g.edge(a).weight, wb = g.edge(b).weight;
    return wa < wb || (wa == wb && a < b);
}

void KruskalRun::mergeSort(const WGraph& g)   // bottom-up merge sort, O(E log E)
{
    int n = sortedCount;
    int* tmp = new int[n > 0 ? n : 1];
    for (int w = 1; w < n; w *= 2)
    {
        for (int lo = 0; lo < n; lo += 2 * w)
        {
            int mid = (lo + w < n) ? lo + w : n;
            int hi = (lo + 2 * w < n) ? lo + 2 * w : n;
            int i = lo, j = mid, k = lo;
            while (i < mid && j < hi)
            {
                if (before(g, sorted[j], sorted[i])) tmp[k++] = sorted[j++];
                else tmp[k++] = sorted[i++];
            }
            while (i < mid) tmp[k++] = sorted[i++];
            while (j < hi) tmp[k++] = sorted[j++];
        }
        for (int i = 0; i < n; i++) sorted[i] = tmp[i];
    }
    delete[] tmp;
}

void KruskalRun::run(const WGraph& g)
{
    clear();
    int V = g.vertexCount(), E = g.edgeCount();
    sortedCount = E;
    sorted = new int[E > 0 ? E : 1];
    for (int i = 0; i < E; i++) sorted[i] = i;
    mergeSort(g);

    UnionFind uf(V);
    steps = new KruskalStep[E > 0 ? E : 1];
    mst = new int[V > 0 ? V : 1];

    for (int i = 0; i < E; i++)
    {
        if (mstCount == V - 1) break;
        int id = sorted[i];
        const WEdge& e = g.edge(id);
        KruskalStep s;
        s.edgeId = id;
        s.rootU = uf.find(e.u);
        s.rootV = uf.find(e.v);
        s.accepted = uf.unite(e.u, e.v);
        if (s.accepted) { mst[mstCount++] = id; total += e.weight; }
        s.totalWeight = total;
        s.components = uf.components();
        steps[stepCount++] = s;
    }
    isSpanning = (V > 0 && uf.components() == 1);
}

// ======================= Prim =======================
PrimRun::PrimRun() : steps(nullptr), stepCount(0), mst(nullptr), mstCount(0), total(0), reached(0), isSpanning(false) {}

PrimRun::~PrimRun() { clear(); }

void PrimRun::clear()
{
    delete[] steps; delete[] mst;
    steps = nullptr; mst = nullptr;
    stepCount = mstCount = 0; total = 0; reached = 0; isSpanning = false;
}

bool PrimRun::run(const WGraph& g, int start)
{
    clear();
    int V = g.vertexCount();
    if (start < 0 || start >= V) return false;

    bool* inTree = new bool[V];
    for (int i = 0; i < V; i++) inTree[i] = false;
    MinHeap heap(2 * g.edgeCount() + 1);   // each undirected edge is pushed at most twice
    steps = new PrimStep[V];
    mst = new int[V];

    inTree[start] = true; reached = 1;
    PrimStep s0; s0.edgeId = -1; s0.fromVertex = -1; s0.newVertex = start; s0.weight = 0; s0.totalWeight = 0;
    steps[stepCount++] = s0;
    pushFrontier(g, start, inTree, heap);

    HeapItem it;
    while (heap.pop(it))
    {
        if (inTree[it.extra]) continue;   // stale entry: other end already joined
        int to = it.extra;
        const WEdge& e = g.edge(it.id);
        inTree[to] = true; reached++;
        mst[mstCount++] = it.id;
        total += e.weight;
        PrimStep s;
        s.edgeId = it.id; s.fromVertex = g.otherEnd(it.id, to); s.newVertex = to;
        s.weight = e.weight; s.totalWeight = total;
        steps[stepCount++] = s;
        pushFrontier(g, to, inTree, heap);
    }
    isSpanning = (reached == V);
    delete[] inTree;
    return true;
}

int PrimRun::frontierEdges(const WGraph& g, const bool* inTree, int* out)
{
    int c = 0;
    for (int i = 0; i < g.edgeCount(); i++)
    {
        const WEdge& e = g.edge(i);
        if (inTree[e.u] != inTree[e.v]) out[c++] = i;
    }
    return c;
}

// ======================= Validator =======================
int Validator::componentCount(const WGraph& g)
{
    UnionFind uf(g.vertexCount());
    for (int i = 0; i < g.edgeCount(); i++) uf.unite(g.edge(i).u, g.edge(i).v);
    return uf.components();
}

bool Validator::isConnected(const WGraph& g) { return componentCount(g) == 1; }

bool Validator::validateSpanningTree(const WGraph& g, const int* ids, int count, int reportedTotal, string& why)
{
    int V = g.vertexCount(), E = g.edgeCount();
    int needed = V - componentCount(g);
    if (count != needed) { why = "wrong edge count (expected " + std::to_string(needed) + ")"; return false; }
    bool* seen = new bool[E > 0 ? E : 1];
    for (int i = 0; i < E; i++) seen[i] = false;
    UnionFind uf(V);
    int sum = 0;
    bool ok = true;
    for (int i = 0; i < count && ok; i++)
    {
        int id = ids[i];
        if (id < 0 || id >= E) { why = "edge id out of range"; ok = false; }
        else if (seen[id]) { why = "edge used twice"; ok = false; }
        else
        {
            seen[id] = true;
            if (!uf.unite(g.edge(id).u, g.edge(id).v)) { why = "cycle found"; ok = false; }
            sum += g.edge(id).weight;
        }
    }
    delete[] seen;
    if (!ok) return false;
    if (sum != reportedTotal) { why = "total weight does not match edges"; return false; }
    why = "ok";
    return true;
}

bool Validator::kruskalStepsSorted(const WGraph& g, const KruskalRun& r)
{
    for (int i = 1; i < r.stepTotal(); i++)
        if (g.edge(r.step(i).edgeId).weight < g.edge(r.step(i - 1).edgeId).weight) return false;
    return true;
}

bool Validator::kruskalMatchesPrim(const KruskalRun& k, const PrimRun& p) { return k.totalWeight() == p.totalWeight(); }

bool Validator::kruskalPickValid(const WGraph& g, const bool* processed, int edgeId)
{
    if (edgeId < 0 || edgeId >= g.edgeCount() || processed[edgeId]) return false;
    for (int i = 0; i < g.edgeCount(); i++)
        if (!processed[i] && g.edge(i).weight < g.edge(edgeId).weight) return false;
    return true;
}

bool Validator::kruskalDecisionCorrect(const WGraph& g, UnionFind& uf, int edgeId, bool playerAccepts)
{
    bool shouldAccept = !uf.connected(g.edge(edgeId).u, g.edge(edgeId).v);
    return playerAccepts == shouldAccept;
}

bool Validator::primPickValid(const WGraph& g, const bool* inTree, int edgeId)
{
    if (edgeId < 0 || edgeId >= g.edgeCount()) return false;
    const WEdge& pe = g.edge(edgeId);
    if (inTree[pe.u] == inTree[pe.v]) return false;
    for (int i = 0; i < g.edgeCount(); i++)
    {
        const WEdge& e = g.edge(i);
        if (inTree[e.u] != inTree[e.v] && e.weight < pe.weight) return false;
    }
    return true;
}