#pragma once
#include <fstream>
#include <iostream>
#include "external/json.hpp"
#include "cityGraph.h"

using json = nlohmann::json;

inline bool readJsonFile(const string& path, json& j)
{
    ifstream file(path);
    if (!file.is_open())
    {
        cout << "Could not open " << path << endl;
        return false;
    }
    j = json::parse(file, nullptr, false);
    if (j.is_discarded())
    {
        cout << "Invalid JSON in " << path << endl;
        return false;
    }
    return true;
}

inline CityGraph* buildGraph(const json& g, int requiredV = -1)
{
    if (!g.contains("vertices") || !g.contains("edges"))
    {
        cout << "Graph is missing vertices or edges" << endl;
        return nullptr;
    }

    int V = (int)g["vertices"].size();
    int E = (int)g["edges"].size();
    if (V <= 0 || (requiredV != -1 && V != requiredV))
    {
        cout << "Graph must have exactly " << requiredV << " vertices" << endl;
        return nullptr;
    }

    CityGraph* city = new CityGraph(V, E);

    for (const auto& v : g["vertices"])
    {
        int id = v.value("id", -1);
        if (id < 0 || id >= V) { delete city; return nullptr; }
        city->position[id] = Vector2f(v.value("x", 0.f), v.value("y", 0.f));
    }

    for (const auto& e : g["edges"])
    {
        int from = e.value("from", -1);
        int to = e.value("to", -1);
        if (from < 0 || from >= V || to < 0 || to >= V) { delete city; return nullptr; }
        city->addStreet(from, to);
    }
    return city;
}

inline CityGraph* loadCityGraph(const string& path, int& winScore)
{
    json j;
    if (!readJsonFile(path, j)) return nullptr;
    winScore = j.value("winScore", 5);
    return buildGraph(j);
}


inline CityGraph* loadQuestionGraph(const string& path, int index, int requiredV,
    string& type, int& start, int& winScore, int& total)
{
    json j;
    if (!readJsonFile(path, j)) return nullptr;

    if (!j.contains("questions") || !j["questions"].is_array() || j["questions"].empty())
    {
        cout << path << " has no questions" << endl;
        return nullptr;
    }

    total = (int)j["questions"].size();
    winScore = j.value("winScore", 4);

    json q = j["questions"][index % total];
    type = q.value("type", "bfs");
    start = q.value("start", 0);
    if (start < 0 || start >= requiredV) start = 0;

    if (!q.contains("vertices") && j.contains("vertices"))  
        q["vertices"] = j["vertices"];

    return buildGraph(q, requiredV);
}