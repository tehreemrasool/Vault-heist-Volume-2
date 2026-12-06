#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include "cityGraph.h"

struct JsonValue
{
    enum Type { J_NULL, J_BOOL, J_NUMBER, J_STRING, J_ARRAY, J_OBJECT };
    Type type = J_NULL;
    double numVal = 0.0;
    bool boolVal = false;
    char* strVal = nullptr;

    JsonValue* items = nullptr;
    char** keys = nullptr; 
    int count = 0;

    ~JsonValue()
    {
        delete[] strVal;
        if (keys)
        {
            for (int i = 0; i < count; i++) delete[] keys[i];
            delete[] keys;
        }
        delete[] items;
    }

    bool contains(const char* key) const
    {
        if (type != J_OBJECT) return false;
        for (int i = 0; i < count; i++)
            if (strcmp(keys[i], key) == 0) return true;
        return false;
    }

    const JsonValue* get(const char* key) const
    {
        if (type != J_OBJECT) return nullptr;
        for (int i = 0; i < count; i++)
            if (strcmp(keys[i], key) == 0) return &items[i];
        return nullptr;
    }

    int valueInt(const char* key, int def) const
    {
        const JsonValue* v = get(key);
        return (v && v->type == J_NUMBER) ? (int)v->numVal : def;
    }

    float valueFloat(const char* key, float def) const
    {
        const JsonValue* v = get(key);
        return (v && v->type == J_NUMBER) ? (float)v->numVal : def;
    }

    const char* valueStr(const char* key, const char* def) const
    {
        const JsonValue* v = get(key);
        return (v && v->type == J_STRING && v->strVal) ? v->strVal : def;
    }
};

namespace JsonParserInternal
{
    inline void skipWs(const char*& p)
    {
        while (*p && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++;
    }

    inline char* parseRawString(const char*& p)
    {
        if (*p != '"') return nullptr;
        p++; 
        const char* start = p;
        int len = 0;
        while (*p && *p != '"')
        {
            if (*p == '\\' && *(p + 1)) { p += 2; len++; }
            else { p++; len++; }
        }
        char* out = new char[len + 1];
        int idx = 0;
        p = start;
        while (*p && *p != '"')
        {
            if (*p == '\\' && *(p + 1))
            {
                p++;
                if (*p == 'n') out[idx++] = '\n';
                else if (*p == 't') out[idx++] = '\t';
                else out[idx++] = *p;
                p++;
            }
            else
            {
                out[idx++] = *p++;
            }
        }
        out[idx] = '\0';
        if (*p == '"') p++; 
        return out;
    }

    inline bool parseValue(const char*& p, JsonValue& out);

    inline bool parseArray(const char*& p, JsonValue& out)
    {
        p++; 
        skipWs(p);
        out.type = JsonValue::J_ARRAY;
        out.count = 0;
        out.items = nullptr;
        if (*p == ']') { p++; return true; }

        int cap = 8;
        out.items = new JsonValue[cap];
        while (*p)
        {
            skipWs(p);
            if (out.count >= cap)
            {
                int newCap = cap * 2;
                JsonValue* next = new JsonValue[newCap];
                for (int i = 0; i < out.count; i++)
                {
                    next[i] = out.items[i];
                    out.items[i].strVal = nullptr;
                    out.items[i].items = nullptr;
                    out.items[i].keys = nullptr;
                    out.items[i].count = 0;
                }
                delete[] out.items;
                out.items = next;
                cap = newCap;
            }
            if (!parseValue(p, out.items[out.count++])) return false;
            skipWs(p);
            if (*p == ',') { p++; continue; }
            if (*p == ']') { p++; return true; }
            return false;
        }
        return false;
    }

    inline bool parseObject(const char*& p, JsonValue& out)
    {
        p++; 
        skipWs(p);
        out.type = JsonValue::J_OBJECT;
        out.count = 0;
        out.items = nullptr;
        out.keys = nullptr;
        if (*p == '}') { p++; return true; }

        int cap = 8;
        out.items = new JsonValue[cap];
        out.keys = new char* [cap];
        while (*p)
        {
            skipWs(p);
            char* k = parseRawString(p);
            if (!k) return false;
            skipWs(p);
            if (*p != ':') { delete[] k; return false; }
            p++; 
            skipWs(p);

            if (out.count >= cap)
            {
                int newCap = cap * 2;
                JsonValue* nextItems = new JsonValue[newCap];
                char** nextKeys = new char* [newCap];
                for (int i = 0; i < out.count; i++)
                {
                    nextKeys[i] = out.keys[i];
                    nextItems[i] = out.items[i];
                    out.items[i].strVal = nullptr;
                    out.items[i].items = nullptr;
                    out.items[i].keys = nullptr;
                    out.items[i].count = 0;
                }
                delete[] out.items;
                delete[] out.keys;
                out.items = nextItems;
                out.keys = nextKeys;
                cap = newCap;
            }

            out.keys[out.count] = k;
            if (!parseValue(p, out.items[out.count]))
            {
                out.count++;
                return false;
            }
            out.count++;

            skipWs(p);
            if (*p == ',') { p++; continue; }
            if (*p == '}') { p++; return true; }
            return false;
        }
        return false;
    }

    inline bool parseValue(const char*& p, JsonValue& out)
    {
        skipWs(p);
        if (!*p) return false;

        if (*p == '{') return parseObject(p, out);
        if (*p == '[') return parseArray(p, out);
        if (*p == '"')
        {
            out.type = JsonValue::J_STRING;
            out.strVal = parseRawString(p);
            return out.strVal != nullptr;
        }
        if (strncmp(p, "true", 4) == 0)
        {
            out.type = JsonValue::J_BOOL;
            out.boolVal = true;
            p += 4;
            return true;
        }
        if (strncmp(p, "false", 5) == 0)
        {
            out.type = JsonValue::J_BOOL;
            out.boolVal = false;
            p += 5;
            return true;
        }
        if (strncmp(p, "null", 4) == 0)
        {
            out.type = JsonValue::J_NULL;
            p += 4;
            return true;
        }
        if (*p == '-' || isdigit((unsigned char)*p))
        {
            char* end = nullptr;
            out.type = JsonValue::J_NUMBER;
            out.numVal = strtod(p, &end);
            if (end == p) return false;
            p = end;
            return true;
        }
        return false;
    }
}

inline bool readJsonFile(const char* path, JsonValue& root)
{
    FILE* file = nullptr;
#ifdef _MSC_VER
    fopen_s(&file, path, "rb");
#else
    file = fopen(path, "rb");
#endif
    if (!file)
    {
        printf("Could not open %s\n", path);
        return false;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (size <= 0)
    {
        fclose(file);
        return false;
    }

    char* buffer = new char[size + 1];
    size_t readBytes = fread(buffer, 1, size, file);
    buffer[readBytes] = '\0';
    fclose(file);

    const char* cursor = buffer;
    bool ok = JsonParserInternal::parseValue(cursor, root);
    delete[] buffer;

    if (!ok)
    {
        printf("Invalid JSON in %s\n", path);
        return false;
    }
    return true;
}

inline CityGraph* buildGraph(const JsonValue& g, int requiredV = -1)
{
    const JsonValue* verts = g.get("vertices");
    const JsonValue* edges = g.get("edges");
    if (!verts || verts->type != JsonValue::J_ARRAY || !edges || edges->type != JsonValue::J_ARRAY)
    {
        printf("Graph is missing vertices or edges\n");
        return nullptr;
    }

    int V = verts->count;
    int E = edges->count;
    if (V <= 0 || (requiredV != -1 && V != requiredV))
    {
        printf("Graph must have exactly %d vertices\n", requiredV);
        return nullptr;
    }

    CityGraph* city = new CityGraph(V, E);

    for (int i = 0; i < V; i++)
    {
        const JsonValue& v = verts->items[i];
        int id = v.valueInt("id", -1);
        if (id < 0 || id >= V) { delete city; return nullptr; }
        city->position[id] = Vector2f(v.valueFloat("x", 0.f), v.valueFloat("y", 0.f));
    }

    for (int i = 0; i < E; i++)
    {
        const JsonValue& e = edges->items[i];
        int from = e.valueInt("from", -1);
        int to = e.valueInt("to", -1);
        if (from < 0 || from >= V || to < 0 || to >= V) { delete city; return nullptr; }
        city->addStreet(from, to);
    }
    return city;
}

inline CityGraph* loadCityGraph(const char* path, int& winScore)
{
    JsonValue j;
    if (!readJsonFile(path, j)) return nullptr;
    winScore = j.valueInt("winScore", 5);
    return buildGraph(j);
}

inline CityGraph* loadQuestionGraph(const char* path, int index, int requiredV,
    char* typeOut, int typeMaxLen, int& start, int& winScore, int& total)
{
    JsonValue j;
    if (!readJsonFile(path, j)) return nullptr;

    const JsonValue* questions = j.get("questions");
    if (!questions || questions->type != JsonValue::J_ARRAY || questions->count == 0)
    {
        printf("%s has no questions\n", path);
        return nullptr;
    }

    total = questions->count;
    winScore = j.valueInt("winScore", 4);

    const JsonValue& q = questions->items[index % total];
    //const char* tStr = q.valueStr("type", "bfs");
    //strncpy(typeOut, tStr, typeMaxLen - 1);

    const char* tStr = q.valueStr("type", "bfs");
    int k = 0;
    while (tStr[k] != '\0' && k < typeMaxLen - 1)
    {
        typeOut[k] = tStr[k];
        k++;
    }
    typeOut[k] = '\0';
    typeOut[typeMaxLen - 1] = '\0';

    start = q.valueInt("start", 0);
    if (start < 0 || start >= requiredV) start = 0;

    const JsonValue* verts = q.contains("vertices") ? q.get("vertices") : j.get("vertices");
    const JsonValue* edges = q.get("edges");
    if (!verts || verts->type != JsonValue::J_ARRAY || !edges || edges->type != JsonValue::J_ARRAY)
        return nullptr;

    int V = verts->count;
    int E = edges->count;
    if (V <= 0 || (requiredV != -1 && V != requiredV)) return nullptr;

    CityGraph* city = new CityGraph(V, E);
    for (int i = 0; i < V; i++)
    {
        const JsonValue& v = verts->items[i];
        int id = v.valueInt("id", -1);
        if (id < 0 || id >= V) { delete city; return nullptr; }
        city->position[id] = Vector2f(v.valueFloat("x", 0.f), v.valueFloat("y", 0.f));
    }
    for (int i = 0; i < E; i++)
    {
        const JsonValue& e = edges->items[i];
        int from = e.valueInt("from", -1);
        int to = e.valueInt("to", -1);
        if (from < 0 || from >= V || to < 0 || to >= V) { delete city; return nullptr; }
        city->addStreet(from, to);
    }
    return city;
}