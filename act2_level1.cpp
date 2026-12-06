#include <cmath>
#include <climits>
#include "levels.h"
#include "levelLoader.h"

string act2_level1::distText(int d) const { return d == INT_MAX ? "INF" : to_string(d); }

act2_level1::act2_level1(RenderWindow& win)
    : Screen(win), city(nullptr), nextScreen(6)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    if (backgroundTexture.loadFromFile("assets/pictures/act2level1.jfif"))
    {
        hasBackground = true;
        background.setTexture(backgroundTexture);
        background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);
    }
    loadMap();
    restart();
}

act2_level1::~act2_level1() { delete city; }

void act2_level1::onEnter()
{
    isActive = true;
    nextScreen = 6;
    loadMap();
    restart();
}
void act2_level1::loadMap()
{
    delete city;
    city = nullptr;

    JsonValue j;
    const JsonValue* maps = nullptr;
    if (!readJsonFile("assets/levels/level2_1.json", j) ||
        !(maps = j.get("maps")) || maps->type != JsonValue::J_ARRAY || maps->count == 0)
        return;

    const JsonValue& m = maps->items[mapIndex % maps->count];
    const JsonValue* verts = m.get("vertices");
    const JsonValue* edges = m.get("edges");
    if (!verts || verts->type != JsonValue::J_ARRAY || !edges || edges->type != JsonValue::J_ARRAY)
        return;

    int V = verts->count;
    if (V < 2 || V > MAXV) { cout << "level2_1.json: a map needs 2 to " << MAXV << " vertices" << endl; return; }

    CityGraph* g = new CityGraph(V, edges->count);
    for (int i = 0; i < V; i++)
    {
        const JsonValue& v = verts->items[i];
        int id = v.valueInt("id", -1);
        if (id < 0 || id >= V) { delete g; return; }
        g->position[id] = Vector2f(v.valueFloat("x", 0.f), v.valueFloat("y", 0.f));
    }
    for (int i = 0; i < edges->count; i++)
    {
        const JsonValue& e = edges->items[i];
        int from = e.valueInt("from", -1), to = e.valueInt("to", -1), w = e.valueInt("weight", -1);
        if (from < 0 || from >= V || to < 0 || to >= V || w < 0)
        {
            cout << "level2_1.json: bad edge (Dijkstra needs weights >= 0)" << endl;
            delete g;
            return;
        }
        g->addRoad(from, to, w);
    }

    source = m.valueInt("source", 0);
    target = m.valueInt("target", V - 1);
    if (source < 0 || source >= V || target < 0 || target >= V || source == target) { delete g; return; }

    g->list.dijkstra(source);
    optimalCost = g->list.getDistance(target);
    if (optimalCost == INT_MAX) { cout << "level2_1.json: target is unreachable" << endl; delete g; return; }
    heatCapacity = (int)ceil(1.5 * optimalCost) + 2;

    city = g;
}

void act2_level1::restart()
{
    won = failed = assisted = false;
    mistakes = routeHeat = pathLen = stars = 0;
    current = editing = -1;
    phase = P_PICK;
    input = "";
    for (int i = 0; i < MAXV; i++) pending[i] = false;
    if (city) steps.start(city->list, source);
    say("All distances start at INF, except the source.", GREEN);
}
void act2_level1::say(const string& msg, Color c) { feedback = msg; feedbackColor = c; }

void act2_level1::mistake(const string& msg)
{
    mistakes++;
    say(msg + " (+1 Mistake)", RED);
    if (mistakes >= MISTAKE_LIMIT) { failed = true; failReason = "Too many mistakes - the alarm caught you."; }
}

void act2_level1::pickVertex(int u)
{
    if (steps.isSettled(u)) { say("District " + to_string(u) + " is already settled.", GOLD); return; }
    if (!steps.canSettle(u)) { mistake("Pick the unsettled district with the SMALLEST distance."); return; }

    steps.settle(u);
    current = u;
    for (int v = 0; v < city->V; v++) pending[v] = steps.needsRelax(u, v);
    say("District " + to_string(u) + " settled.", GREEN);
    phase = P_UPDATE;
    advanceNeighbour();
}

void act2_level1::advanceNeighbour()
{
    input = "";
    editing = -1;
    for (int v = 0; v < city->V; v++)
        if (pending[v]) { editing = v; return; }

    current = -1;
    phase = P_PICK;
    if (steps.finished()) startPathPhase();
}

void act2_level1::applyUpdate()
{
    if (editing == -1 || input.empty()) return;

    if (stoi(input) != steps.relaxedValue(current, editing))
    {
        input = "";
        mistake("Wrong. New value = min(old, d[" + to_string(current) + "] + road cost).");
        return;
    }
    bool improved = steps.relaxedValue(current, editing) < steps.distance(editing);
    steps.relax(current, editing);
    say(improved ? "Correct - distance improved." : "Correct - old distance was already as good.", GREEN);
    pending[editing] = false;
    advanceNeighbour();
}

void act2_level1::startPathPhase()
{
    phase = P_PATH;
    current = editing = -1;
    path[0] = source;
    pathLen = 1;
    routeHeat = 0;
    say("Distances complete! Now escape along the shortest route.", GREEN);
}

void act2_level1::addToPath(int v)
{
    int last = path[pathLen - 1];
    if (pathLen > 1 && v == path[pathLen - 2]) { undoPath(); return; }
    for (int i = 0; i < pathLen; i++) if (path[i] == v) return;
    if (!city->list.hasEdge(last, v)) { mistake("No road from " + to_string(last) + " to " + to_string(v) + "."); return; }

    path[pathLen++] = v;
    routeHeat += city->list.getCost(last, v);
    say("Moved to district " + to_string(v) + ".", GREEN);

    if (routeHeat > heatCapacity) { failed = true; failReason = "Route too expensive - heat capacity exceeded."; }
    else if (v == target) finishRoute();
}

void act2_level1::undoPath()
{
    if (pathLen <= 1) return;
    routeHeat -= city->list.getCost(path[pathLen - 2], path[pathLen - 1]);
    pathLen--;
    say("Last road removed.", GOLD);
}

void act2_level1::finishRoute()
{
    won = true;
    if (assisted) stars = 1;
    else if (routeHeat == optimalCost && mistakes == 0) stars = 3;
    else if (routeHeat <= 1.25 * optimalCost && mistakes <= 1) stars = 2;
    else stars = 1;
}

// STEP: perform the next correct decision
void act2_level1::doStep()
{
    assisted = true;
    if (phase == P_PICK)
    {
        for (int u = 0; u < city->V; u++)
            if (steps.canSettle(u)) { pickVertex(u); return; }
    }
    else if (phase == P_UPDATE)
    {
        input = to_string(steps.relaxedValue(current, editing));
        applyUpdate();
    }
    else
    {
        int best[MAXV];
        int len = steps.buildPath(target, best);
        int same = 0;
        while (same < pathLen && same < len && path[same] == best[same]) same++;
        while (pathLen > same) undoPath();
        if (pathLen < len) addToPath(best[pathLen]);
    }
}

// RUN: execute the rest of the algorithm
void act2_level1::doRun()
{
    for (int guard = 0; guard < 200 && !won && !failed; guard++) doStep();
}

void act2_level1::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::Escape)
        {
            nextScreen = 2;
            continue;
        }
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::N)
        {
            nextScreen = 7;
            continue;
        }
        if (!city) continue;

        if (e.type == Event::KeyPressed && e.key.code == Keyboard::R) { restart(); continue; }

        if (won)
        {
            if ((e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) ||
                (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left))
            {
                mapIndex++;          
                nextScreen = 7;
            }
            continue;
        }
        if (failed) continue;

        if (e.type == Event::TextEntered && phase == P_UPDATE)
        {
            if (e.text.unicode >= '0' && e.text.unicode <= '9' && input.size() < 3)
                input += static_cast<char>(e.text.unicode);
        }

        if (e.type == Event::KeyPressed)
        {
            if (e.key.code == Keyboard::BackSpace)
            {
                if (phase == P_UPDATE && !input.empty()) input.pop_back();
                else if (phase == P_PATH) undoPath();
            }
            if (e.key.code == Keyboard::Enter && phase == P_UPDATE) applyUpdate();
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

            if (FloatRect(720.f, 625.f, 150.f, 48.f).contains(click)) { doStep(); continue; }
            if (FloatRect(885.f, 625.f, 150.f, 48.f).contains(click)) { doRun(); continue; }
            if (FloatRect(1050.f, 625.f, 150.f, 48.f).contains(click)) { restart(); continue; }
            if (phase == P_UPDATE && FloatRect(240.f, 625.f, 180.f, 48.f).contains(click)) { applyUpdate(); continue; }

            int node = city->getClickedNode(click, RADIUS);
            if (node == -1) continue;

            if (phase == P_PICK) pickVertex(node);
            else if (phase == P_UPDATE)
            {
                if (pending[node]) { editing = node; input = ""; }
                else say("Update the BLUE neighbours first.", GOLD);
            }
            else addToPath(node);
        }
    }
}

void act2_level1::drawText(const string& s, float x, float y, int size, Color color, bool centered)
{
    Text t(s, font, size);
    t.setFillColor(color);
    if (centered)
    {
        FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    }
    t.setPosition(x, y);
    window.draw(t);
}

void act2_level1::drawButton(float x, float y, float w, float h, const string& label, Color outline)
{
    RectangleShape btn(Vector2f(w, h));
    btn.setPosition(x, y);
    btn.setFillColor(Color(26, 54, 64));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(outline);
    window.draw(btn);
    drawText(label, x + w / 2.f, y + h / 2.f, 25, LIGHT, true);
}

void act2_level1::drawEdges()
{
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        Color c = GREY;
        float th = 4.f;

        if (phase == P_UPDATE && ((e.u == current && e.v == editing) || (e.v == current && e.u == editing)))
        {
            c = GOLD; th = 8.f;
        }
        if (phase == P_PATH)
            for (int k = 0; k + 1 < pathLen; k++)
                if ((e.u == path[k] && e.v == path[k + 1]) || (e.v == path[k] && e.u == path[k + 1]))
                {
                    c = GREEN; th = 9.f;
                }

        Vector2f a = city->position[e.u], b = city->position[e.v];
        drawGraphEdge(window, a, b, th, c);
    }

    // weights are drawn after all roads so no line crosses a number
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        Vector2f mid = (city->position[e.u] + city->position[e.v]) / 2.f;
        CircleShape badge(14.f);
        badge.setOrigin(14.f, 14.f);
        badge.setPosition(mid);
        badge.setFillColor(Color(8, 16, 22));
        badge.setOutlineThickness(1.5f);
        badge.setOutlineColor(GREY);
        window.draw(badge);
        drawText(to_string(city->list.getCost(e.u, e.v)), mid.x, mid.y, 21, LIGHT, true);
    }
}

void act2_level1::drawNodes()
{
    for (int i = 0; i < city->V; i++)
    {
        Vector2f p = city->position[i];
        Color fill(14, 28, 34), outline = GREY, text = LIGHT;
        float th = 3.f;
        string tag;

        if (steps.isSettled(i)) { fill = Color(35, 95, 95); outline = Color(110, 190, 190); tag = "done"; }
        if (phase == P_UPDATE && pending[i]) { fill = Color(20, 50, 90); outline = BLUE; th = 6.f; tag = "update"; }
        if (phase == P_UPDATE && (i == current || i == editing))
        {
            if (i == current) { fill = GOLD; outline = Color::White; text = Color::Black; tag = "current"; th = 5.f; }
            else { outline = GOLD; tag = "typing"; }
        }
        if (phase == P_PATH)
        {
            if (i == target) { outline = GOLD; th = 6.f; tag = "AIRFIELD"; }
            if (i == source) tag = "VAULT";
            for (int k = 0; k < pathLen; k++)
                if (path[k] == i)
                {
                    fill = Color(35, 110, 80); outline = GREEN; th = 5.f;
                    if (i != source && i != target) tag = "step " + to_string(k);
                }
        }

        CircleShape c(RADIUS);
        c.setOrigin(RADIUS, RADIUS);
        c.setPosition(p);
        c.setFillColor(fill);
        c.setOutlineThickness(th);
        c.setOutlineColor(outline);
        window.draw(c);
        drawText(to_string(i), p.x, p.y, 26, text, true);
        if (!tag.empty()) drawText(tag, p.x, p.y + RADIUS + 15.f, 18, LIGHT, true);

        // distance written on top of the node
        bool typing = (phase == P_UPDATE && i == editing);
        string d = distText(steps.distance(i));
        if (typing) d += " > " + (input.empty() ? string("?") : input);

        Text t("d = " + d, font, 21);
        float w = t.getLocalBounds().width + 14.f;
        RectangleShape box(Vector2f(w, 27.f));
        box.setPosition(p.x - w / 2.f, p.y - RADIUS - 36.f);
        box.setFillColor(typing ? Color(120, 90, 30) : Color(8, 16, 22, 235));
        box.setOutlineThickness(typing ? 3.f : 1.5f);
        box.setOutlineColor(typing ? GOLD : outline);
        window.draw(box);
        drawText("d = " + d, p.x, p.y - RADIUS - 23.f, 21, LIGHT, true);
    }
}

void act2_level1::drawTable()
{
    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28, 190));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);

    drawText("DISTANCE TABLE", 970, 148, 26, GOLD, true);
    drawText("District", 750, 172, 21, GREEN);
    drawText("Distance", 870, 172, 21, GREEN);
    drawText("Via", 990, 172, 21, GREEN);
    drawText("State", 1080, 172, 21, GREEN);

    for (int i = 0; i < city->V; i++)
    {
        float y = 205.f + i * 32.f;
        Color c = (phase == P_UPDATE && i == current) ? GOLD : LIGHT;
        drawText(to_string(i), 770, y, 23, c);
        drawText(distText(steps.distance(i)), 890, y, 23, c);
        drawText(steps.parentOf(i) == -1 ? "-" : to_string(steps.parentOf(i)), 998, y, 23, c);
        string st = steps.isSettled(i) ? "settled" : (steps.distance(i) == INT_MAX ? "unseen" : "frontier");
        if (phase == P_PATH && !steps.isSettled(i)) st = "unreachable";
        drawText(st, 1080, y, 23, c);
    }
}

void act2_level1::drawQuestionPanel()
{
    RectangleShape qBox(Vector2f(1170, 155));
    qBox.setPosition(60, 535);
    qBox.setFillColor(Color(12, 22, 28, 210));
    qBox.setOutlineThickness(2);
    qBox.setOutlineColor(GOLD);
    window.draw(qBox);

    if (phase == P_PICK)
        drawText("Click the unsettled district with the SMALLEST distance.", 80, 548, 28, LIGHT);
    else if (phase == P_UPDATE)
    {
        drawText("Road " + to_string(current) + " - " + to_string(editing) + " : type the new distance of district " +
            to_string(editing) + " and press Enter.", 80, 548, 28, LIGHT);
        RectangleShape box(Vector2f(140, 48));
        box.setPosition(80, 625);
        box.setFillColor(Color(8, 16, 22));
        box.setOutlineThickness(2);
        box.setOutlineColor(GREEN);
        window.draw(box);
        drawText(input.empty() ? "_" : input, 150, 649, 28, GOLD, true);
        drawButton(240, 625, 180, 48, "SUBMIT", GOLD);
    }
    else
    {
        drawText("Q: Shortest path from district " + to_string(source) + " to district " + to_string(target) +
            "?  Click the districts in order.", 80, 548, 28, LIGHT);
        string r = "Route:  ";
        for (int k = 0; k < pathLen; k++) r += (k ? " -> " : "") + to_string(path[k]);
        drawText(r + "      (Backspace = undo)", 80, 630, 25, GREEN);
    }

    drawText(feedback, 80, 588, 23, feedbackColor);
    drawButton(720, 625, 150, 48, "STEP", Color(68, 123, 106));
    drawButton(885, 625, 150, 48, "RUN", Color(68, 123, 106));
    drawButton(1050, 625, 150, 48, "RESTART", Color(68, 123, 106));
}

void act2_level1::drawResult()
{
    if (!won && !failed) return;

    RectangleShape dim(Vector2f(1280, 720));
    dim.setFillColor(Color(0, 0, 0, 220));
    window.draw(dim);

    if (failed)
    {
        drawText("ESCAPE FAILED  (0 Stars)", 640, 270, 58, RED, true);
        drawText(failReason, 640, 350, 30, LIGHT, true);
        drawText("Press R to Restart or ESC for Map", 640, 420, 28, GREEN, true);
        return;
    }

    int best[MAXV];
    int len = steps.buildPath(target, best);
    string ref;
    for (int k = 0; k < len; k++) ref += (k ? " -> " : "") + to_string(best[k]);

    drawText("LEVEL 2.1 COMPLETE!", 640, 200, 60, GOLD, true);
    drawText("Stars: " + to_string(stars) + " / 3     Mistakes: " + to_string(mistakes) +
        (assisted ? "     (STEP/RUN used)" : ""), 640, 285, 32, LIGHT, true);
    drawText("Your route cost: " + to_string(routeHeat) + "     Optimal cost: " + to_string(optimalCost), 640, 340, 30, LIGHT, true);
    drawText("Reference path: " + ref, 640, 390, 30, GREEN, true);
    drawText("Dijkstra settles the closest district first; with no negative roads its distance is final.", 640, 450, 24, LIGHT, true);
    drawText("Click or press ENTER for Level 2.2.  R to replay.", 640, 510, 26, GREEN, true);
}

void act2_level1::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBackground)
    {
        window.draw(background);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 180));
        window.draw(tint);
    }
    drawText("LEVEL 2.1  -  FASTEST ESCAPE", 60, 25, 40, LIGHT);

    if (!city)
    {
        drawText("Could not load assets/levels/level3.json (see console). ESC: Map", 60, 120, 28, RED);
        return;
    }

    drawText("Vault: " + to_string(source) + "     Mistakes: " + to_string(mistakes) + "/" + to_string(MISTAKE_LIMIT) +
        "     Route heat: " + to_string(routeHeat) + "/" + to_string(heatCapacity) +
        "     |     R: Restart     ESC: Map", 60, 78, 22, GREEN);

    drawEdges();
    drawNodes();
    drawTable();
    drawQuestionPanel();
    drawResult();
}