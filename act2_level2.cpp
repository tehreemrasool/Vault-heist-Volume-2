#include <cmath>
#include "levels.h"
#include "levelLoader.h"

act2_level2::act2_level2(RenderWindow& win)
    : Screen(win), city(nullptr), nextScreen(7)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    if (backgroundTexture.loadFromFile("assets/pictures/act2level2.jfif"))
    {
        hasBackground = true;
        background.setTexture(backgroundTexture);
        background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);
    }
    loadMap();
    restart();
}

act2_level2::~act2_level2() { delete city; }

void act2_level2::onEnter()
{
    isActive = true;
    nextScreen = 7;
    loadMap();
    restart();
}
void act2_level2::loadMap()
{
    delete city;
    city = nullptr;

    JsonValue j;
    const JsonValue* maps = nullptr;
    if (!readJsonFile("assets/levels/level2_2.json", j) ||
        !(maps = j.get("maps")) || maps->type != JsonValue::J_ARRAY || maps->count == 0)
        return;

    const JsonValue& m = maps->items[mapIndex % maps->count];
    const JsonValue* verts = m.get("vertices");
    const JsonValue* edges = m.get("edges");
    if (!verts || verts->type != JsonValue::J_ARRAY || !edges || edges->type != JsonValue::J_ARRAY)
        return;

    int V = verts->count;
    int E = edges->count;
    if (V < 2 || V > MAXV || E < 1 || E > MAXE) { cout << "level2_2.json: too many vertices or edges" << endl; return; }

    CityGraph* g = new CityGraph(V, E);
    for (int i = 0; i < V; i++)
    {
        const JsonValue& v = verts->items[i];
        int id = v.valueInt("id", -1);
        if (id < 0 || id >= V) { delete g; return; }
        g->position[id] = Vector2f(v.valueFloat("x", 0.f), v.valueFloat("y", 0.f));
    }
    for (int i = 0; i < E; i++)
    {
        const JsonValue& e = edges->items[i];
        int from = e.valueInt("from", -1), to = e.valueInt("to", -1), w = e.valueInt("weight", 0);
        if (from < 0 || from >= V || to < 0 || to >= V || from == to ||
            g->list.hasEdge(from, to) || g->list.hasEdge(to, from))
        {
            cout << "level2_2.json: bad or repeated road" << endl;
            delete g;
            return;
        }
        g->list.addOneDirection(from, to);
        g->list.setCost(from, to, w);
        g->matrix.addEdgeUni(from, to);
        g->edgeList.addEdge(from, to);
        g->edgeList.addCost(from, to, w);
    }

    source = m.valueInt("source", 0);
    if (source < 0 || source >= V) { delete g; return; }
    g->list.bellmanFord(source);
    hasCycle = false;
    for (int i = 0; i < g->edgeList.size(); i++)
    {
        Edge e = g->edgeList.get(i);
        if (g->list.getDistance(e.u) != INT_MAX &&
            g->list.getDistance(e.u) + g->list.getCost(e.u, e.v) < g->list.getDistance(e.v))
            hasCycle = true;
    }
    city = g;
}

void act2_level2::restart()
{
    phase = P_RELAX;
    timer = 0.f;
    playing = true;
    pickedLen = mistakes = 0;
    won = failed = false;
    if (city) steps.start(city->list, city->edgeList, source);
    say("Every distance starts at INF, except the Vault.", GREEN);
}
void act2_level2::say(const string& msg, Color c) { feedback = msg; feedbackColor = c; }

void act2_level2::mistake(const string& msg)
{
    mistakes++;
    say(msg + " (+1 Heat)", RED);
    if (mistakes >= MISTAKE_LIMIT) failed = true;
}

string act2_level2::valueText(int d) const { return d == INT_MAX ? "INF" : to_string(d); }

void act2_level2::relaxOne()
{
    if (!city || phase != P_RELAX) return;
    if (steps.finished())
    {
        phase = P_ASK;
        say("Relaxing is over. Study the check pass, then answer.", GREEN);
        return;
    }
    steps.step();
    Edge e = city->edgeList.get(steps.lastRoad());
    string u = to_string(e.u), v = to_string(e.v);

    if (steps.offeredValue() == INT_MAX)
        say("d[" + u + "] is still INF, nothing to relax.", LIGHT);
    else
    {
        string sum = "d[" + u + "] + (" + to_string(city->list.getCost(e.u, e.v)) + ") = " + to_string(steps.offeredValue());
        string old = "d[" + v + "] = " + valueText(steps.oldValue());
        if (steps.checking())
            say("Check: " + sum + (steps.lastImproved() ? "  is LESS than  " : "  is not less than  ") + old, GOLD);
        else if (steps.lastImproved())
            say(sum + "  beats  " + old + "  ->  updated", GREEN);
        else
            say(sum + "  does not beat  " + old, LIGHT);
    }
}

void act2_level2::relaxPass()
{
    if (!city || phase != P_RELAX) return;
    do { relaxOne(); } while (phase == P_RELAX && !steps.finished() && steps.lastRoad() != city->edgeList.size() - 1);
    timer = 0.f;
}
void act2_level2::relaxAll()
{
    while (city && phase == P_RELAX) relaxOne();
}

void act2_level2::update(float time)
{
    if (!city || phase != P_RELAX || !playing) return;
    timer += time < 0.1f ? time : 0.1f;
    float wait = steps.checking() ? 1.4f : 0.8f;
    if (timer >= wait) { timer = 0.f; relaxOne(); }
}

void act2_level2::answer(bool saidYes)
{
    if (saidYes != hasCycle)
    {
        mistake(saidYes ? "No - no road REACHABLE from the Vault could still improve."
            : "Look again - a road could still improve in the check pass.");
        return;
    }
    if (hasCycle)
    {
        phase = P_CYCLE;
        pickedLen = 0;
        say("Correct! Now click the districts of the cycle, following the arrows.", GREEN);
    }
    else won = true;
}

int act2_level2::cycleCost(const int nodes[], int len) const
{
    int total = 0;
    for (int i = 0; i < len; i++) total += city->list.getCost(nodes[i], nodes[(i + 1) % len]);
    return total;
}

string act2_level2::cycleText(const int nodes[], int len) const
{
    string s;
    for (int i = 0; i < len; i++) s += to_string(nodes[i]) + " -> ";
    if (len > 0) s += to_string(nodes[0]);
    return s;
}

void act2_level2::clickNode(int v)
{
    if (pickedLen > 1 && v == picked[0]) { submitCycle(); return; }
    for (int i = 0; i < pickedLen; i++) if (picked[i] == v) return;
    if (pickedLen > 0 && !city->list.hasEdge(picked[pickedLen - 1], v))
    {
        say("There is no arrow from " + to_string(picked[pickedLen - 1]) + " to " + to_string(v) + ".", GOLD);
        return;
    }
    picked[pickedLen++] = v;
    say("Click the first district again (or SUBMIT) to close the cycle.", LIGHT);
}

void act2_level2::submitCycle()
{
    if (pickedLen < 2 || !city->list.hasEdge(picked[pickedLen - 1], picked[0]))
    {
        mistake("That does not close into a cycle.");
        pickedLen = 0;
        return;
    }
    if (steps.distance(picked[0]) == INT_MAX)
    {
        mistake("That cycle cannot be reached from the Vault.");
        pickedLen = 0;
        return;
    }
    if (cycleCost(picked, pickedLen) >= 0)
    {
        mistake("That cycle costs " + to_string(cycleCost(picked, pickedLen)) + ", which is not negative.");
        pickedLen = 0;
        return;
    }
    won = true;
}
void act2_level2::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::KeyPressed && (e.key.code == Keyboard::Escape))
        {
            nextScreen = 2;
            continue;
        }
        if (e.type == Event::KeyPressed && (e.key.code == Keyboard::N))
        {
            nextScreen = 12;
            continue;
        }
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::M)   
        {
            mapIndex++;
            loadMap();
            restart();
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
                nextScreen = 12;
            }
            continue;
        }
        if (failed) continue;

        if (e.type == Event::KeyPressed)
        {
            if (e.key.code == Keyboard::Space && phase == P_RELAX) playing = !playing;
            if (e.key.code == Keyboard::BackSpace && phase == P_CYCLE && pickedLen > 0) pickedLen--;
            if (e.key.code == Keyboard::Enter && phase == P_CYCLE) submitCycle();
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

            if (FloatRect(1050.f, 628.f, 150.f, 46.f).contains(click)) { restart(); continue; }

            if (phase == P_RELAX)
            {
                if (FloatRect(80.f, 628.f, 150.f, 46.f).contains(click)) playing = !playing;
                else if (FloatRect(245.f, 628.f, 150.f, 46.f).contains(click)) { playing = false; relaxOne(); }
                else if (FloatRect(410.f, 628.f, 170.f, 46.f).contains(click)) { playing = false; relaxPass(); }
                else if (FloatRect(595.f, 628.f, 150.f, 46.f).contains(click)) relaxAll();
            }
            else if (phase == P_ASK)
            {
                if (FloatRect(80.f, 628.f, 150.f, 46.f).contains(click)) answer(true);
                else if (FloatRect(245.f, 628.f, 150.f, 46.f).contains(click)) answer(false);
            }
            else
            {
                if (FloatRect(80.f, 628.f, 150.f, 46.f).contains(click)) submitCycle();
                else if (FloatRect(245.f, 628.f, 150.f, 46.f).contains(click)) pickedLen = 0;
                else
                {
                    int node = city->getClickedNode(click, RADIUS);
                    if (node != -1) clickNode(node);
                }
            }
        }
    }
}
void act2_level2::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void act2_level2::drawButton(float x, float y, float w, float h, const string& label, Color outline)
{
    RectangleShape btn(Vector2f(w, h));
    btn.setPosition(x, y);
    btn.setFillColor(Color(26, 54, 64));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(outline);
    window.draw(btn);
    drawText(label, x + w / 2.f, y + h / 2.f, 24, LIGHT, true);
}

void act2_level2::drawRoads()
{
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        Color c = GREY;
        float th = 4.f;

        if (phase == P_RELAX && i == steps.lastRoad()) { c = GOLD; th = 8.f; }
        if (phase == P_CYCLE || won)
            for (int k = 0; k < pickedLen; k++)
            {
                bool closing = (k == pickedLen - 1);
                if (closing && !won) continue;
                if (picked[k] == e.u && picked[(k + 1) % pickedLen] == e.v) { c = GREEN; th = 9.f; }
            }

        Vector2f a = city->position[e.u], b = city->position[e.v];
        drawGraphEdge(window, a, b, th, c);

        Vector2f d = b - a;
        Vector2f u = d / (float)sqrt(d.x * d.x + d.y * d.y), side(-u.y, u.x);
        Vector2f tip = b - u * (RADIUS + 4.f);
        ConvexShape head(3);
        head.setPoint(0, tip);
        head.setPoint(1, tip - u * 20.f + side * 10.f);
        head.setPoint(2, tip - u * 20.f - side * 10.f);
        head.setFillColor(c == GREY ? LIGHT : c);
        window.draw(head);
    }
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        Vector2f mid = (city->position[e.u] + city->position[e.v]) / 2.f;
        int w = city->list.getCost(e.u, e.v);
        CircleShape badge(15.f);
        badge.setOrigin(15.f, 15.f);
        badge.setPosition(mid);
        badge.setFillColor(Color(8, 16, 22));
        badge.setOutlineThickness(w < 0 ? 3.f : 1.5f);
        badge.setOutlineColor(w < 0 ? RED : GREY);
        window.draw(badge);
        drawText(to_string(w), mid.x, mid.y, 21, w < 0 ? RED : LIGHT, true);
    }
}

void act2_level2::drawNodes()
{
    for (int i = 0; i < city->V; i++)
    {
        Vector2f p = city->position[i];
        Color fill(14, 28, 34), outline = GREY, text = LIGHT;
        float th = 3.f;
        string tag = (i == source) ? "Vault" : "";

        if (steps.distance(i) != INT_MAX) { fill = Color(35, 95, 95); outline = Color(110, 190, 190); }
        if (phase == P_RELAX && steps.lastRoad() >= 0)
        {
            Edge e = city->edgeList.get(steps.lastRoad());
            if (i == e.u) { outline = GOLD; th = 6.f; tag = "from"; }
            if (i == e.v) { fill = GOLD; outline = Color::White; th = 5.f; text = Color::Black; tag = "to"; }
        }
        for (int k = 0; k < pickedLen; k++)
            if (picked[k] == i)
            {
                fill = Color(35, 110, 80); outline = GREEN; th = 6.f; text = LIGHT;
                tag = "cycle " + to_string(k + 1);
            }

        CircleShape c(RADIUS);
        c.setOrigin(RADIUS, RADIUS);
        c.setPosition(p);
        c.setFillColor(fill);
        c.setOutlineThickness(th);
        c.setOutlineColor(outline);
        window.draw(c);
        drawText(to_string(i), p.x, p.y, 26, text, true);
        if (!tag.empty()) drawText(tag, p.x, p.y + RADIUS + 16.f, 18, LIGHT, true);

        string d = "d = " + valueText(steps.distance(i));
        Text t(d, font, 21);
        float w = t.getLocalBounds().width + 14.f;
        RectangleShape box(Vector2f(w, 27.f));
        box.setPosition(p.x - w / 2.f, p.y - RADIUS - 36.f);
        box.setFillColor(Color(8, 16, 22, 235));
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(outline);
        window.draw(box);
        drawText(d, p.x, p.y - RADIUS - 23.f, 21, LIGHT, true);
    }
}

void act2_level2::drawSidePanel()
{
    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28, 190));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);

    drawText("DISTANCES", 850, 148, 25, GOLD, true);
    drawText("Node", 735, 170, 20, GREEN);
    drawText("d", 825, 170, 20, GREEN);
    drawText("Via", 915, 170, 20, GREEN);
    for (int i = 0; i < city->V; i++)
    {
        float y = 200.f + i * 30.f;
        drawText(to_string(i), 745, y, 22, LIGHT);
        drawText(valueText(steps.distance(i)), 825, y, 22, LIGHT);
        drawText(steps.parentOf(i) == -1 ? "-" : to_string(steps.parentOf(i)), 920, y, 22, LIGHT);
    }

    drawText("ROAD ORDER", 1100, 148, 25, GOLD, true);
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        bool now = (phase == P_RELAX && i == steps.lastRoad());
        string row = (now ? "> " : "   ") + to_string(e.u) + " -> " + to_string(e.v) +
            "   (" + to_string(city->list.getCost(e.u, e.v)) + ")";
        drawText(row, 1040, 172.f + i * 27.f, 21, now ? GOLD : LIGHT);
    }
}

void act2_level2::drawBottomPanel()
{
    RectangleShape box(Vector2f(1170, 155));
    box.setPosition(60, 535);
    box.setFillColor(Color(12, 22, 28, 210));
    box.setOutlineThickness(2);
    box.setOutlineColor(GOLD);
    window.draw(box);

    if (phase == P_RELAX)
    {
        string head = steps.checking() ? "CHECK PASS: can any road STILL improve a distance?"
            : "Relaxing every road - pass " + to_string(steps.passNumber()) + " of " + to_string(steps.totalPasses());
        drawText(head, 80, 548, 28, LIGHT);
        drawButton(80, 628, 150, 46, playing ? "PAUSE" : "PLAY", GOLD);
        drawButton(245, 628, 150, 46, "STEP", Color(68, 123, 106));
        drawButton(410, 628, 170, 46, "NEXT PASS", Color(68, 123, 106));
        drawButton(595, 628, 150, 46, "RUN", Color(68, 123, 106));
    }
    else if (phase == P_ASK)
    {
        drawText("Q: Is there a NEGATIVE CYCLE reachable from the Vault?", 80, 548, 28, LIGHT);
        drawButton(80, 628, 150, 46, "YES", GOLD);
        drawButton(245, 628, 150, 46, "NO", GOLD);
    }
    else
    {
        drawText("Q: Click the districts that form the negative cycle, in arrow order.", 80, 548, 28, LIGHT);
        drawButton(80, 628, 150, 46, "SUBMIT", GOLD);
        drawButton(245, 628, 150, 46, "CLEAR", Color(68, 123, 106));
        string s;
        for (int i = 0; i < pickedLen; i++) s += (i ? " -> " : "") + to_string(picked[i]);
        drawText("Cycle:  " + s, 420, 638, 24, GREEN);
    }
    drawText(feedback, 80, 590, 23, feedbackColor);
    drawButton(1050, 628, 150, 46, "RESTART", Color(68, 123, 106));
}

void act2_level2::drawResult()
{
    if (!won && !failed) return;

    RectangleShape dim(Vector2f(1280, 720));
    dim.setFillColor(Color(0, 0, 0, 220));
    window.draw(dim);

    int ref[MAXV];
    int len = hasCycle ? steps.findCycle(ref) : 0;
    string answerText = hasCycle ? "Negative cycle:  " + cycleText(ref, len) + "   (cost " + to_string(cycleCost(ref, len)) + ")"
        : "No negative cycle is reachable from the Vault.";

    if (failed)
    {
        drawText("ALARM TRIGGERED  (0 Stars)", 640, 250, 56, RED, true);
        drawText(answerText, 640, 340, 30, LIGHT, true);
        drawText("Press R to Restart or ESC for Map", 640, 430, 28, GREEN, true);
        return;
    }

    int stars = mistakes == 0 ? 3 : (mistakes == 1 ? 2 : 1);
    drawText("LEVEL 2.2 COMPLETE!", 640, 220, 60, GOLD, true);
    drawText("Stars: " + to_string(stars) + " / 3     Mistakes: " + to_string(mistakes), 640, 305, 32, LIGHT, true);
    drawText(answerText, 640, 370, 30, GREEN, true);
    drawText("After V-1 passes all shortest distances are final, unless a negative cycle keeps lowering them.",
        640, 440, 24, LIGHT, true);
    drawText("Click or press ENTER for the map.  R to replay.", 640, 510, 26, GREEN, true);
}

void act2_level2::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBackground)
    {
        window.draw(background);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 180));
        window.draw(tint);
    }
    drawText("LEVEL 2.2  -  TOLL TRAP", 60, 25, 40, LIGHT);

    if (!city)
    {
        drawText("Could not load assets/levels/level4.json (see console). ESC: Map", 60, 120, 28, RED);
        return;
    }

    drawText("Vault: " + to_string(source) + "     Heat: " + to_string(mistakes) + "/" + to_string(MISTAKE_LIMIT) +
        "     |     SPACE: Pause     R: Restart     M: Next map     ESC: Map", 60, 78, 22, GREEN);

    drawRoads();
    drawNodes();
    drawSidePanel();
    drawBottomPanel();
    drawResult();
}