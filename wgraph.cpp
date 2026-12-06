#include "wgraph.h"
#include <cstdio>
#include <cstdlib>

// ======================= WGraph =======================
WGraph::WGraph(int vertices, int maxEdges) : V(vertices), E(0), maxE(maxEdges)
{
    labels = new string[V > 0 ? V : 1];
    px = new float[V > 0 ? V : 1];
    py = new float[V > 0 ? V : 1];
    adj = new WAdjNode * [V > 0 ? V : 1];
    edgeArr = new WEdge[maxE > 0 ? maxE : 1];
    for (int i = 0; i < V; i++) { adj[i] = nullptr; px[i] = 0; py[i] = 0; }
}

WGraph::~WGraph()
{
    for (int i = 0; i < V; i++)
        while (adj[i] != nullptr) { WAdjNode* o = adj[i]; adj[i] = o->next; delete o; }
    delete[] adj; delete[] labels; delete[] px; delete[] py; delete[] edgeArr;
}

void WGraph::push(int from, int to, int w, int id)
{
    WAdjNode* n = new WAdjNode;
    n->to = to; n->weight = w; n->edgeId = id;
    n->next = adj[from];
    adj[from] = n;
}

void WGraph::setVertex(int id, const string& label, float x, float y)
{
    if (id < 0 || id >= V) return;
    labels[id] = label; px[id] = x; py[id] = y;
}

int WGraph::addEdge(int u, int v, int weight, bool directed, int capacity)
{
    if (u < 0 || u >= V || v < 0 || v >= V || u == v || E >= maxE) return -1;
    if (hasEdge(u, v)) return -1;
    WEdge e; e.id = E; e.u = u; e.v = v; e.weight = weight; e.capacity = capacity; e.directed = directed;
    edgeArr[E] = e;
    push(u, v, weight, E);
    if (!directed) push(v, u, weight, E);
    return E++;
}

bool WGraph::hasEdge(int u, int v) const
{
    for (WAdjNode* n = adj[u]; n != nullptr; n = n->next)
        if (n->to == v) return true;
    return false;
}

// ======================= UnionFind =======================
UnionFind::UnionFind(int size) : n(size), comps(size)
{
    parent = new int[n > 0 ? n : 1];
    rnk = new int[n > 0 ? n : 1];
    for (int i = 0; i < n; i++) { parent[i] = i; rnk[i] = 0; }
}
UnionFind::~UnionFind() { delete[] parent; delete[] rnk; }

int UnionFind::find(int x)
{
    while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
    return x;
}

bool UnionFind::unite(int a, int b)
{
    int ra = find(a), rb = find(b);
    if (ra == rb) return false;
    if (rnk[ra] < rnk[rb]) { int t = ra; ra = rb; rb = t; }
    parent[rb] = ra;
    if (rnk[ra] == rnk[rb]) rnk[ra]++;
    comps--;
    return true;
}

// ======================= Tiny JSON reader (private to this file) =======================
namespace
{
    class JsonValue
    {
    public:
        static const int T_NULL = 0, T_BOOL = 1, T_NUMBER = 2, T_STRING = 3, T_ARRAY = 4, T_OBJECT = 5;
        int type;
        bool boolean;
        double number;
        string text;
        int count, cap;
        JsonValue** items;
        string* keys;

        JsonValue() : type(T_NULL), boolean(false), number(0), count(0), cap(0), items(nullptr), keys(nullptr) {}
        ~JsonValue()
        {
            for (int i = 0; i < count; i++) delete items[i];
            delete[] items; delete[] keys;
        }
        JsonValue(const JsonValue&) = delete;
        JsonValue& operator=(const JsonValue&) = delete;

        void add(const string& key, JsonValue* v)
        {
            if (count == cap)
            {
                int nc = (cap == 0) ? 4 : cap * 2;
                JsonValue** ni = new JsonValue * [nc];
                string* nk = new string[nc];
                for (int i = 0; i < count; i++) { ni[i] = items[i]; nk[i] = keys[i]; }
                delete[] items; delete[] keys;
                items = ni; keys = nk; cap = nc;
            }
            items[count] = v; keys[count] = key; count++;
        }
        const JsonValue* get(const string& key) const
        {
            if (type != T_OBJECT) return nullptr;
            for (int i = 0; i < count; i++) if (keys[i] == key) return items[i];
            return nullptr;
        }
        const JsonValue* at(int i) const { return (type == T_ARRAY && i >= 0 && i < count) ? items[i] : nullptr; }
        int size() const { return count; }
        int asInt(int def = 0) const { return type == T_NUMBER ? (int)(number < 0 ? number - 0.5 : number + 0.5) : def; }
        float asFloat(float def = 0) const { return type == T_NUMBER ? (float)number : def; }
        bool asBool(bool def = false) const { return type == T_BOOL ? boolean : def; }
        string asString(const string& def = "") const { return type == T_STRING ? text : def; }
    };

    class JsonParser
    {
        const string& s;
        int pos;
        string err;

        void ws() { while (pos < (int)s.size() && (s[pos] == ' ' || s[pos] == '\n' || s[pos] == '\r' || s[pos] == '\t')) pos++; }
        void fail(const string& m) { if (err.empty()) err = m + " (at character " + std::to_string(pos) + ")"; }

        bool parseStringRaw(string& out)
        {
            if (pos >= (int)s.size() || s[pos] != '"') { fail("expected string"); return false; }
            pos++;
            out = "";
            while (pos < (int)s.size() && s[pos] != '"')
            {
                char c = s[pos++];
                if (c == '\\' && pos < (int)s.size())
                {
                    char n = s[pos++];
                    if (n == 'n') out += '\n';
                    else if (n == 't') out += '\t';
                    else if (n == 'u') { out += '?'; pos += 4; }
                    else out += n;
                }
                else out += c;
            }
            if (pos >= (int)s.size()) { fail("unterminated string"); return false; }
            pos++;
            return true;
        }
        JsonValue* parseValue()
        {
            ws();
            if (pos >= (int)s.size()) { fail("unexpected end"); return nullptr; }
            char c = s[pos];
            if (c == '{' || c == '[')
            {
                bool isObj = (c == '{');
                char close = isObj ? '}' : ']';
                JsonValue* v = new JsonValue;
                v->type = isObj ? JsonValue::T_OBJECT : JsonValue::T_ARRAY;
                pos++; ws();
                if (pos < (int)s.size() && s[pos] == close) { pos++; return v; }
                while (true)
                {
                    string key;
                    ws();
                    if (isObj)
                    {
                        if (!parseStringRaw(key)) { delete v; return nullptr; }
                        ws();
                        if (pos >= (int)s.size() || s[pos] != ':') { fail("expected ':'"); delete v; return nullptr; }
                        pos++;
                    }
                    JsonValue* child = parseValue();
                    if (!child) { delete v; return nullptr; }
                    v->add(key, child);
                    ws();
                    if (pos < (int)s.size() && s[pos] == ',') { pos++; continue; }
                    if (pos < (int)s.size() && s[pos] == close) { pos++; break; }
                    fail("expected ',' or closing bracket"); delete v; return nullptr;
                }
                return v;
            }
            if (c == '"')
            {
                JsonValue* v = new JsonValue; v->type = JsonValue::T_STRING;
                if (!parseStringRaw(v->text)) { delete v; return nullptr; }
                return v;
            }
            if (s.compare(pos, 4, "true") == 0) { JsonValue* v = new JsonValue; v->type = JsonValue::T_BOOL; v->boolean = true; pos += 4; return v; }
            if (s.compare(pos, 5, "false") == 0) { JsonValue* v = new JsonValue; v->type = JsonValue::T_BOOL; v->boolean = false; pos += 5; return v; }
            if (s.compare(pos, 4, "null") == 0) { JsonValue* v = new JsonValue; pos += 4; return v; }
            char* end = nullptr;
            const char* start = s.c_str() + pos;
            double d = strtod(start, &end);
            if (end == start) { fail("unexpected character"); return nullptr; }
            JsonValue* v = new JsonValue; v->type = JsonValue::T_NUMBER; v->number = d;
            pos += (int)(end - start);
            return v;
        }
    public:
        JsonParser(const string& src) : s(src), pos(0) {}
        JsonValue* parse()
        {
            JsonValue* v = parseValue();
            if (!v) return nullptr;
            ws();
            if (pos != (int)s.size()) { fail("extra text after JSON"); delete v; return nullptr; }
            return v;
        }
        const string& error() const { return err; }
    };

    bool readFile(const string& path, string& out)
    {
        FILE* f = nullptr;
#ifdef _MSC_VER
        if (fopen_s(&f, path.c_str(), "rb") != 0) f = nullptr;
#else
        f = fopen(path.c_str(), "rb");
#endif
        if (!f) return false;
        char buf[1024];
        size_t n;
        out = "";
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
        fclose(f);
        return true;
    }
}

// ======================= LevelLoader =======================
WGraph* LevelLoader::load(const string& path, LevelInfo& info, string& error)
{
    int count = 0;
    return load(path, info, error, 0, count);
}

// If the file has a "maps" array, map number mapIndex is used (mapCount = how many there are).
// Otherwise the file itself is the single map (mapCount = 1), which is how Level 3 loads.
WGraph* LevelLoader::load(const string& path, LevelInfo& info, string& error, int mapIndex, int& mapCount)
{
    string text;
    if (!readFile(path, text)) { error = "cannot open " + path; return nullptr; }

    JsonParser parser(text);
    JsonValue* root = parser.parse();
    if (!root) { error = parser.error(); return nullptr; }

    const JsonValue* src = root;
    mapCount = 1;
    const JsonValue* maps = root->get("maps");
    if (maps && maps->type == JsonValue::T_ARRAY && maps->size() > 0)
    {
        mapCount = maps->size();
        if (mapIndex < 0 || mapIndex >= mapCount)
        {
            error = "map index out of range"; delete root; return nullptr;
        }
        src = maps->at(mapIndex);
    }

    const JsonValue* vs = src->get("vertices");
    const JsonValue* es = src->get("edges");
    if (!vs || !es || vs->type != JsonValue::T_ARRAY || es->type != JsonValue::T_ARRAY)
    {
        error = "missing 'vertices' or 'edges' array"; delete root; return nullptr;
    }

    int V = vs->size(), E = es->size();
    WGraph* g = new WGraph(V, E);

    for (int i = 0; i < V; i++)
    {
        const JsonValue* o = vs->at(i);
        const JsonValue* id = o->get("id");
        if (!id || id->asInt(-1) < 0 || id->asInt(-1) >= V)
        {
            error = "vertex id must be 0.." + std::to_string(V - 1); delete g; delete root; return nullptr;
        }
        const JsonValue* lb = o->get("label");
        const JsonValue* x = o->get("x");
        const JsonValue* y = o->get("y");
        g->setVertex(id->asInt(), lb ? lb->asString() : std::to_string(id->asInt()),
            x ? x->asFloat() : 0.f, y ? y->asFloat() : 0.f);
    }
    for (int i = 0; i < E; i++)
    {
        const JsonValue* o = es->at(i);
        const JsonValue* f = o->get("from");
        const JsonValue* t = o->get("to");
        const JsonValue* w = o->get("weight");
        const JsonValue* d = o->get("directed");
        const JsonValue* c = o->get("capacity");
        if (!f || !t || !w)
        {
            error = "edge " + std::to_string(i) + " needs from/to/weight"; delete g; delete root; return nullptr;
        }
        int id = g->addEdge(f->asInt(), t->asInt(), w->asInt(), d ? d->asBool() : false, c ? c->asInt() : 0);
        if (id != i)
        {
            error = "edge " + std::to_string(i) + " invalid (bad endpoint, self-loop or duplicate)"; delete g; delete root; return nullptr;
        }
    }

    // id / algorithm come from the top level; the rest prefer the map and fall back to the top level
    const JsonValue* v;
    info.level = (v = root->get("id")) ? v->asString() : "";
    info.title = ((v = src->get("title")) || (v = root->get("title"))) ? v->asString() : "";
    info.algorithm = ((v = src->get("algorithm")) || (v = root->get("algorithm"))) ? v->asString() : "";
    info.mission = ((v = src->get("mission")) || (v = root->get("mission"))) ? v->asString() : "";
    info.startVertex = ((v = src->get("startVertex")) || (v = root->get("startVertex"))) ? v->asInt() : 0;
    const JsonValue* ex = src->get("expected");
    if (!ex) ex = root->get("expected");
    info.expectedWeight = (ex && (v = ex->get("mstWeight"))) ? v->asInt() : 0;
    info.expectedEdgeCount = (ex && (v = ex->get("mstEdgeCount"))) ? v->asInt() : V - 1;
    info.expectedFlag = -1;
    if (ex && ((v = ex->get("possible")) || (v = ex->get("bipartite"))))
        info.expectedFlag = v->asBool() ? 1 : 0;

    delete root;
    return g;
}