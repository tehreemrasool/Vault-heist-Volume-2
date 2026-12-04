#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdlib>
#include <string>
#include "graph.h"

using namespace sf;
using namespace std;

struct CityGraph
{
    int V;
    Graph list;
    GraphMatrix matrix;
    EdgeList edgeList;
    Vector2f* position;

    CityGraph(int vertices, int maxEdges)
        : V(vertices), list(vertices), matrix(vertices), edgeList(maxEdges)
    {
        position = new Vector2f[V];
    }

    ~CityGraph()
    {
        delete[] position;
    }

    CityGraph(const CityGraph&) = delete;
    CityGraph& operator=(const CityGraph&) = delete;

    void addStreet(int u, int v)
    {
        if (u == v || list.hasEdge(u, v)) return;
        list.addTwoDirection(u, v);
        matrix.addEdgeBI(u, v);
        edgeList.addEdge(u, v);
    }

    // Builds exactly `groups` connected components (no edges between groups)
    void generateGroups(int groups, int extraPerGroup, FloatRect bounds, float minSpacing = 100.f)
    {
        placeNodes(bounds, minSpacing);

        int* order = new int[V];
        for (int i = 0; i < V; i++) order[i] = i;
        for (int i = V - 1; i > 0; i--)
        {
            int j = rand() % (i + 1);
            int t = order[i]; order[i] = order[j]; order[j] = t;
        }

        for (int g = 0; g < groups; g++)
        {
            int members[32];
            int m = 0;
            for (int i = g; i < V; i += groups) members[m++] = order[i];

            // spanning tree inside the group
            for (int k = 1; k < m; k++)
                addStreet(members[k], members[rand() % k]);

            // a few extra edges inside the group
            for (int e = 0; e < extraPerGroup; e++)
                for (int tries = 0; tries < 20; tries++)
                {
                    int a = members[rand() % m], b = members[rand() % m];
                    if (a != b && !list.hasEdge(a, b)) { addStreet(a, b); break; }
                }
        }
        delete[] order;

    }
        // Places nodes randomly inside bounds with minimum spacing
        void placeNodes(FloatRect bounds, float minSpacing = 115.f)
        {
            for (int i = 0; i < V; i++)
            {
                bool placed = false;
                for (int attempt = 0; attempt < 200 && !placed; attempt++)
                {
                    float x = bounds.left + static_cast<float>(rand() % static_cast<int>(bounds.width));
                    float y = bounds.top + static_cast<float>(rand() % static_cast<int>(bounds.height));
                    Vector2f candidate(x, y);

                    bool tooClose = false;
                    for (int j = 0; j < i; j++)
                    {
                        float dx = candidate.x - position[j].x;
                        float dy = candidate.y - position[j].y;
                        if (dx * dx + dy * dy < minSpacing * minSpacing)
                        {
                            tooClose = true;
                            break;
                        }
                    }

                    if (!tooClose)
                    {
                        position[i] = candidate;
                        placed = true;
                    }
                }
                // Fallback grid position if space is tight
                if (!placed)
                    position[i] = Vector2f(bounds.left + (i % 3) * 180.f, bounds.top + (i / 3) * 160.f);
            }
        }

        // Generates a random connected undirected graph and random non-overlapping node positions
        void generateRandom(int targetEdges, FloatRect bounds, float minSpacing = 115.f)
        {
            placeNodes(bounds, minSpacing);

            // 2. Build a random spanning tree first so every district is reachable
            int* order = new int[V];
            for (int i = 0; i < V; i++) order[i] = i;
            for (int i = V - 1; i > 0; i--)
            {
                int j = rand() % (i + 1);
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }

            int edgesAdded = 0;
            for (int i = 1; i < V; i++)
            {
                int parent = order[rand() % i];
                addStreet(order[i], parent);
                edgesAdded++;
            }
            delete[] order;

            // 3. Add extra random edges until targetEdges is reached
            int maxPossible = V * (V - 1) / 2;
            if (targetEdges > maxPossible) targetEdges = maxPossible;

            int safety = 0;
            while (edgesAdded < targetEdges && safety < 500)
            {
                int u = rand() % V;
                int v = rand() % V;
                if (u != v && !list.hasEdge(u, v))
                {
                    addStreet(u, v);
                    edgesAdded++;
                }
                safety++;
            }
        }
    // Returns clicked vertex index, or -1 if none clicked
    int getClickedNode(Vector2f click, float radius = 28.f) const
    {
        for (int i = 0; i < V; i++)
        {
            float dx = click.x - position[i].x;
            float dy = click.y - position[i].y;
            if (dx * dx + dy * dy <= radius * radius)
                return i;
        }
        return -1;
    }
};

// Generic helper to draw a thick line between two points
inline void drawGraphEdge(RenderWindow& window, Vector2f a, Vector2f b, float thickness, Color color)
{
    Vector2f d = b - a;
    RectangleShape line(Vector2f(sqrt(d.x * d.x + d.y * d.y), thickness));
    line.setOrigin(0, thickness / 2.f);
    line.setPosition(a);
    line.setRotation(atan2(d.y, d.x) * 180.f / 3.14159265f);
    line.setFillColor(color);
    window.draw(line);
}

// Generic graph renderer usable in ANY level
inline void drawCityGraph(
    RenderWindow& window,
    const CityGraph& g,
    const Font& font,
    float radius = 28.f,
    int targetNode = -1,
    const bool* selectedNodes = nullptr)
{
    const Color GREY{ 90, 100, 108 };
    const Color GOLD{ 240, 185, 70 };
    const Color BLUE{ 70, 140, 220 };
    const Color GREEN{ 135, 250, 192 };
    const Color LIGHT{ 230, 240, 242 };

    // 1. Draw all edges
    for (int i = 0; i < g.edgeList.size(); i++)
    {
        Edge e = g.edgeList.get(i);
        drawGraphEdge(window, g.position[e.u], g.position[e.v], 4.f, GREY);
    }

    // 2. Draw all vertices
    for (int i = 0; i < g.V; i++)
    {
        bool isTarget = (i == targetNode);
        bool isSelected = (selectedNodes != nullptr && selectedNodes[i]);

        CircleShape c(radius);
        c.setOrigin(radius, radius);
        c.setPosition(g.position[i]);
        c.setFillColor(isSelected ? GOLD : (isTarget ? Color(35, 95, 80) : Color(14, 28, 34)));
        c.setOutlineThickness((isSelected || isTarget) ? 5.f : 3.f);
        c.setOutlineColor(isSelected ? Color::White : (isTarget ? GREEN : BLUE));
        window.draw(c);

        Text label(to_string(i), font, 26);
        label.setFillColor(isSelected ? Color::Black : LIGHT);
        FloatRect b = label.getLocalBounds();
        label.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        label.setPosition(g.position[i]);
        window.draw(label);
    }
}
// state: 0 normal | 1 visited | 2 frontier | 3 current | 4 selected | 10+k solved component k
inline void drawCityGraphStates(RenderWindow& window, const CityGraph& g, const Font& font,
    float radius, const int* state, const string* tags)
{
    const Color GREY{ 90, 100, 108 };
    const Color GOLD{ 240, 185, 70 };
    const Color BLUE{ 70, 140, 220 };
    const Color LIGHT{ 230, 240, 242 };

    for (int i = 0; i < g.edgeList.size(); i++)
    {
        Edge e = g.edgeList.get(i);
        drawGraphEdge(window, g.position[e.u], g.position[e.v], 4.f, GREY);
    }

    for (int i = 0; i < g.V; i++)
    {
        int st = state[i];
        Color fill(14, 28, 34), outline = BLUE, text = LIGHT;
        float th = 3.f;

        if (st == 1) { fill = Color(35, 95, 95);  outline = Color(110, 190, 190); }
        else if (st == 2) { fill = Color(20, 50, 90); outline = BLUE; th = 6.f; }
        else if (st == 3 || st == 4) { fill = GOLD; outline = Color::White; th = 5.f; text = Color::Black; }
        else if (st >= 10)
        {
            int k = (st - 10) % 3;
            if (k == 0) { fill = Color(35, 95, 80);  outline = Color(135, 250, 192); }
            if (k == 1) { fill = Color(90, 60, 130); outline = Color(190, 150, 255); }
            if (k == 2) { fill = Color(120, 70, 30); outline = Color(255, 160, 80); }
            th = 5.f;
        }

        CircleShape c(radius);
        c.setOrigin(radius, radius);
        c.setPosition(g.position[i]);
        c.setFillColor(fill);
        c.setOutlineThickness(th);
        c.setOutlineColor(outline);
        window.draw(c);

        Text label(to_string(i), font, 26);
        label.setFillColor(text);
        FloatRect b = label.getLocalBounds();
        label.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        label.setPosition(g.position[i]);
        window.draw(label);

        if (tags != nullptr && !tags[i].empty())
        {
            Text tg(tags[i], font, 20);
            tg.setFillColor(LIGHT);
            FloatRect tb = tg.getLocalBounds();
            tg.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
            tg.setPosition(g.position[i].x, g.position[i].y + radius + 16.f);
            window.draw(tg);
        }
    }
}