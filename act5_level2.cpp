#include <cmath>
#include "levels.h"
#include "levelLoader.h"

act5_level2::act5_level2(RenderWindow& win)
    : Screen(win), net(nullptr), nextScreen(13)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    if (backgroundTexture.loadFromFile("assets/pictures/act5level2.jfif"))
    {
        hasBackground = true;
        background.setTexture(backgroundTexture);
        background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);
    }
    loadMap();
    restart();
}

act5_level2::~act5_level2() { delete net; }

void act5_level2::onEnter()
{
    isActive = true;
    nextScreen = 13;
    loadMap();
    restart();
}
void act5_level2::loadMap()
{
    delete net;
    net = nullptr;

    JsonValue j;
    const JsonValue* maps = nullptr;
    if (!readJsonFile("assets/levels/level5_2.json", j) ||
        !(maps = j.get("maps")) || maps->type != JsonValue::J_ARRAY || maps->count == 0)
        return;

    const JsonValue& m = maps->items[mapIndex % maps->count];
    const JsonValue* verts = m.get("vertices");
    const JsonValue* edges = m.get("edges");
    if (!verts || verts->type != JsonValue::J_ARRAY || !edges || edges->type != JsonValue::J_ARRAY)
        return;

    int n = verts->count;
    int e = edges->count;
    if (n < 2 || n > MAXV || e < 1 || e > MAXE) { cout << "level5_2.json: too many vertices or roads" << endl; return; }

    FlowNetwork* f = new FlowNetwork(n);
    for (int i = 0; i < n; i++)
    {
        const JsonValue& v = verts->items[i];
        int id = v.valueInt("id", -1);
        if (id < 0 || id >= n) { delete f; return; }
        position[id] = Vector2f(v.valueFloat("x", 0.f), v.valueFloat("y", 0.f));
    }
    roadCount = 0;
    for (int i = 0; i < e; i++)
    {
        const JsonValue& r = edges->items[i];
        int from = r.valueInt("from", -1), to = r.valueInt("to", -1), cap = r.valueInt("capacity", 0);
        if (!f->addRoad(from, to, cap))
        {
            cout << "level5_2.json: bad road (needs capacity > 0 and no road in the opposite direction)" << endl;
            delete f;
            return;
        }
        roadU[roadCount] = from;
        roadV[roadCount] = to;
        roadCount++;
    }

    source = m.valueInt("source", 0);
    sink = m.valueInt("sink", n - 1);
    if (source < 0 || source >= n || sink < 0 || sink >= n || source == sink) { delete f; return; }

    maxFlow = f->referenceMaxFlow(source, sink);
    if (maxFlow <= 0) { cout << "level5_2.json: no flow is possible" << endl; delete f; return; }

    V = n;
    net = f;
}

void act5_level2::restart()
{
    pathLen = roundNumber = mistakes = bottle = 0;
    won = failed = assisted = false;
    input = "";
    for (int i = 0; i < MAXV; i++) picked[i] = false;
    if (net) { net->reset(); startPath(); }
    say("Click districts to build an augmenting path from the Vault to the Airfield.", GREEN);
}

void act5_level2::say(const string& msg, Color c) { feedback = msg; feedbackColor = c; }

void act5_level2::mistake(const string& msg)
{
    mistakes++;
    say(msg + " (+1 Heat)", RED);
    if (mistakes >= MISTAKE_LIMIT) failed = true;
}

string act5_level2::pathText() const
{
    string s;
    for (int i = 0; i < pathLen; i++) s += (i ? " -> " : "") + to_string(path[i]);
    return s;
}
void act5_level2::startPath()
{
    phase = P_PATH;
    path[0] = source;
    pathLen = 1;
    input = "";
    roundNumber++;
}

void act5_level2::clickNode(int v)
{
    int last = path[pathLen - 1];
    if (pathLen > 1 && v == path[pathLen - 2]) { pathLen--; say("Last step removed.", GOLD); return; }
    for (int i = 0; i < pathLen; i++) if (path[i] == v) return;

    if (net->getResidual(last, v) <= 0)
    {
        say("No free capacity from " + to_string(last) + " to " + to_string(v) + ".", GOLD);
        return;
    }
    path[pathLen++] = v;
    if (net->hasRoad(last, v)) say("Moved to " + to_string(v) + ".", GREEN);
    else say("Moved to " + to_string(v) + " by UNDOING flow on road " + to_string(v) + " -> " + to_string(last) + ".", GOLD);

    if (v == sink) finishPath();
}
void act5_level2::finishPath()
{
    int best[MAXV], bestLen = 0;
    net->findPath(source, sink, best, bestLen);
    if (pathLen > bestLen)
    {
        mistake("Edmonds-Karp takes the path with the FEWEST roads (" + to_string(bestLen - 1) + " here).");
        startPath();
        roundNumber--;
        return;
    }
    bottle = net->bottleneck(path, pathLen);
    phase = P_AMOUNT;
    input = "";
    say("Good path. How much flow fits? (smallest free capacity on it)", GREEN);
}

void act5_level2::submitAmount()
{
    if (input.empty()) return;
    if (stoi(input) != bottle)
    {
        input = "";
        mistake("Wrong. The flow is limited by the smallest free capacity on the path.");
        return;
    }
    net->push(path, pathLen, bottle);
    say("Pushed " + to_string(bottle) + " along " + pathText() + ".", GREEN);

    int next[MAXV], len = 0;
    if (net->findPath(source, sink, next, len)) startPath();
    else
    {
        phase = P_CUT;
        for (int i = 0; i < V; i++) picked[i] = false;
        pathLen = 0;
        say("No path left! Total flow = " + to_string(net->totalFlow(source)) + ". Now find the minimum cut.", GREEN);
    }
}

void act5_level2::submitCut()
{
    if (!picked[source] || picked[sink])
    {
        mistake("The source side must contain the Vault and not the Airfield.");
        return;
    }
    int cap = net->cutCapacity(picked);
    if (cap != net->totalFlow(source))
    {
        mistake("That cut holds " + to_string(cap) + " but the flow is " + to_string(net->totalFlow(source)) + ".");
        return;
    }
    won = true;
}
void act5_level2::doStep()
{
    assisted = true;
    if (phase == P_PATH)
    {
        int best[MAXV], len = 0;
        if (net->findPath(source, sink, best, len))
        {
            for (int i = 0; i < len; i++) path[i] = best[i];
            pathLen = len;
            bottle = net->bottleneck(path, pathLen);
            phase = P_AMOUNT;
            say("Shortest augmenting path found by BFS.", GREEN);
        }
    }
    else if (phase == P_AMOUNT)
    {
        input = to_string(bottle);
        submitAmount();
    }
    else
    {
        net->minCutSide(source, picked);
        submitCut();
    }
}

void act5_level2::doRun()
{
    for (int guard = 0; guard < 100 && !won && !failed; guard++) doStep();
}

void act5_level2::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::KeyPressed && (e.key.code == Keyboard::Escape || e.key.code == Keyboard::N))
        {
            nextScreen = 2;
            continue;
        }
        if (!net) continue;
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::R) { restart(); continue; }

        if (won)
        {
            if ((e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) ||
                (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left))
            {
                mapIndex++;
                nextScreen = 2;
            }
            continue;
        }
        if (failed) continue;

        if (e.type == Event::TextEntered && phase == P_AMOUNT)
        {
            if (e.text.unicode >= '0' && e.text.unicode <= '9' && input.size() < 3)
                input += static_cast<char>(e.text.unicode);
        }
        if (e.type == Event::KeyPressed)
        {
            if (e.key.code == Keyboard::BackSpace)
            {
                if (phase == P_AMOUNT && !input.empty()) input.pop_back();
                else if (phase == P_PATH && pathLen > 1) { pathLen--; say("Last step removed.", GOLD); }
            }
            if (e.key.code == Keyboard::Enter)
            {
                if (phase == P_AMOUNT) submitAmount();
                else if (phase == P_CUT) submitCut();
            }
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

            if (FloatRect(720.f, 625.f, 150.f, 48.f).contains(click)) { doStep(); continue; }
            if (FloatRect(885.f, 625.f, 150.f, 48.f).contains(click)) { doRun(); continue; }
            if (FloatRect(1050.f, 625.f, 150.f, 48.f).contains(click)) { restart(); continue; }
            if (phase == P_AMOUNT && FloatRect(240.f, 625.f, 180.f, 48.f).contains(click)) { submitAmount(); continue; }
            if (phase == P_CUT && FloatRect(80.f, 625.f, 150.f, 48.f).contains(click)) { submitCut(); continue; }
            if (phase == P_CUT && FloatRect(245.f, 625.f, 150.f, 48.f).contains(click))
            {
                for (int i = 0; i < V; i++) picked[i] = false;
                continue;
            }

            int node = -1;
            for (int i = 0; i < V; i++)
            {
                float dx = click.x - position[i].x, dy = click.y - position[i].y;
                if (dx * dx + dy * dy <= RADIUS * RADIUS) node = i;
            }
            if (node == -1) continue;
            if (phase == P_PATH) clickNode(node);
            else if (phase == P_CUT) picked[node] = !picked[node];
        }
    }
}


void act5_level2::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void act5_level2::drawButton(float x, float y, float w, float h, const string& label, Color outline)
{
    RectangleShape btn(Vector2f(w, h));
    btn.setPosition(x, y);
    btn.setFillColor(Color(26, 54, 64));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(outline);
    window.draw(btn);
    drawText(label, x + w / 2.f, y + h / 2.f, 25, LIGHT, true);
}

void act5_level2::drawRoads()
{
    bool showCut = (phase == P_CUT || won);

    for (int i = 0; i < roadCount; i++)
    {
        int u = roadU[i], v = roadV[i];
        int f = net->flowOn(u, v), cap = net->getCapacity(u, v);
        Color c = f > 0 ? Color(110, 190, 190) : GREY;
        float th = 4.f + (f > 0 ? 3.f : 0.f);

        if (phase == P_PATH || phase == P_AMOUNT)
            for (int k = 0; k + 1 < pathLen; k++)
                if ((path[k] == u && path[k + 1] == v) || (path[k] == v && path[k + 1] == u)) { c = GOLD; th = 9.f; }
        if (showCut && picked[u] && !picked[v]) { c = RED; th = 8.f; }

        Vector2f a = position[u], b = position[v];
        drawGraphEdge(window, a, b, th, c);
        Vector2f d = b - a;
        Vector2f dir = d / (float)sqrt(d.x * d.x + d.y * d.y), side(-dir.y, dir.x);
        Vector2f tip = b - dir * (RADIUS + 4.f);
        ConvexShape head(3);
        head.setPoint(0, tip);
        head.setPoint(1, tip - dir * 20.f + side * 10.f);
        head.setPoint(2, tip - dir * 20.f - side * 10.f);
        head.setFillColor(c == GREY ? LIGHT : c);
        window.draw(head);
        (void)cap;
    }
    for (int i = 0; i < roadCount; i++)
    {
        int u = roadU[i], v = roadV[i];
        int f = net->flowOn(u, v), cap = net->getCapacity(u, v);
        Vector2f mid = (position[u] + position[v]) / 2.f;
        string label = to_string(f) + "/" + to_string(cap);
        Text t(label, font, 21);
        float w = t.getLocalBounds().width + 14.f;
        RectangleShape box(Vector2f(w, 26.f));
        box.setOrigin(w / 2.f, 13.f);
        box.setPosition(mid);
        box.setFillColor(Color(8, 16, 22));
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(f == cap ? GOLD : GREY);     
        window.draw(box);
        drawText(label, mid.x, mid.y - 2.f, 21, f > 0 ? GREEN : LIGHT, true);
    }
}

void act5_level2::drawNodes()
{
    for (int i = 0; i < V; i++)
    {
        Vector2f p = position[i];
        Color fill(14, 28, 34), outline = BLUE, text = LIGHT;
        float th = 3.f;
        string tag = (i == source) ? "Vault" : (i == sink ? "Airfield" : "");

        if (phase == P_PATH || phase == P_AMOUNT)
            for (int k = 0; k < pathLen; k++)
                if (path[k] == i) { fill = Color(35, 110, 80); outline = GREEN; th = 5.f; }
        if (phase == P_CUT || won)
        {
            if (picked[i]) { fill = Color(120, 90, 30); outline = GOLD; th = 5.f; tag = "S side"; }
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
    }
}

void act5_level2::drawSidePanel()
{
    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28, 190));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);

    drawText("RESIDUAL TABLE", 970, 148, 25, GOLD, true);
    drawText("Road", 740, 168, 20, GREEN);
    drawText("Flow/Cap", 860, 168, 20, GREEN);
    drawText("Free", 975, 168, 20, GREEN);
    drawText("Undo", 1060, 168, 20, GREEN);
    for (int i = 0; i < roadCount; i++)
    {
        int u = roadU[i], v = roadV[i];
        float y = 193.f + i * 22.f;
        drawText(to_string(u) + " -> " + to_string(v), 740, y, 20, LIGHT);
        drawText(to_string(net->flowOn(u, v)) + "/" + to_string(net->getCapacity(u, v)), 870, y, 20, LIGHT);
        drawText(to_string(net->getResidual(u, v)), 985, y, 20, net->getResidual(u, v) > 0 ? GREEN : GREY);
        drawText(to_string(net->getResidual(v, u)), 1070, y, 20, net->getResidual(v, u) > 0 ? GOLD : GREY);
    }
    drawText("Total flow: " + to_string(net->totalFlow(source)), 740, 495 - 28, 24, GOLD);
}

void act5_level2::drawBottomPanel()
{
    RectangleShape box(Vector2f(1170, 155));
    box.setPosition(60, 535);
    box.setFillColor(Color(12, 22, 28, 210));
    box.setOutlineThickness(2);
    box.setOutlineColor(GOLD);
    window.draw(box);

    if (phase == P_PATH)
    {
        drawText("Round " + to_string(roundNumber) + ":  click the shortest augmenting path (fewest roads), Vault to Airfield.", 80, 548, 27, LIGHT);
        drawText("Path:  " + pathText() + "      (Backspace = undo)", 80, 640, 21, GREEN);
    }
    else if (phase == P_AMOUNT)
    {
        drawText("Path " + pathText() + ":  type the bottleneck and press Enter.", 80, 548, 27, LIGHT);
        RectangleShape inputBox(Vector2f(140, 48));
        inputBox.setPosition(80, 625);
        inputBox.setFillColor(Color(8, 16, 22));
        inputBox.setOutlineThickness(2);
        inputBox.setOutlineColor(GREEN);
        window.draw(inputBox);
        drawText(input.empty() ? "_" : input, 150, 649, 28, GOLD, true);
        drawButton(240, 625, 180, 48, "SUBMIT", GOLD);
    }
    else
    {
        drawText("Q: click every district on the SOURCE side of the minimum cut, then SUBMIT.", 80, 548, 27, LIGHT);
        drawButton(80, 625, 150, 48, "SUBMIT", GOLD);
        drawButton(245, 625, 150, 48, "CLEAR", Color(68, 123, 106));
        if (picked[source] && !picked[sink])
            drawText("Cut capacity: " + to_string(net->cutCapacity(picked)), 420, 637, 24, GREEN);
    }
    drawText(feedback, 80, 585, 22, feedbackColor);
    drawButton(720, 625, 150, 48, "STEP", Color(68, 123, 106));
    drawButton(885, 625, 150, 48, "RUN", Color(68, 123, 106));
    drawButton(1050, 625, 150, 48, "RESTART", Color(68, 123, 106));
}

void act5_level2::drawResult()
{
    if (!won && !failed) return;

    RectangleShape dim(Vector2f(1280, 720));
    dim.setFillColor(Color(0, 0, 0, 220));
    window.draw(dim);

    if (failed)
    {
        drawText("ALARM TRIGGERED  (0 Stars)", 640, 270, 56, RED, true);
        drawText("Press R to Restart or ESC for Map", 640, 360, 28, GREEN, true);
        return;
    }

    int stars = assisted ? 1 : (mistakes == 0 ? 3 : (mistakes <= 2 ? 2 : 1));
    string cutNodes;
    for (int i = 0; i < V; i++) if (picked[i]) cutNodes += to_string(i) + " ";

    drawText("LEVEL 5.2 COMPLETE!", 640, 190, 60, GOLD, true);
    drawText("Stars: " + to_string(stars) + " / 3     Mistakes: " + to_string(mistakes) +
        (assisted ? "     (STEP/RUN used)" : ""), 640, 270, 32, LIGHT, true);
    drawText("Max flow = " + to_string(net->totalFlow(source)) + "      Reference (Edmonds-Karp) = " + to_string(maxFlow), 640, 330, 30, GREEN, true);
    drawText("Min cut: source side { " + cutNodes + "}  capacity = " + to_string(net->cutCapacity(picked)), 640, 385, 30, GREEN, true);
    drawText("Max-flow = min-cut. Flow in = flow out at every district, and no road exceeds its capacity.", 640, 450, 23, LIGHT, true);
    drawText(string("Checks:  capacity ") + (net->respectsCapacity() ? "OK" : "BAD") +
        "   conservation " + (net->conservesFlow(source, sink) ? "OK" : "BAD") +
        "   no augmenting path " + (net->isMaximum(source, sink) ? "OK" : "BAD"), 640, 490, 23, LIGHT, true);
    drawText("Click or press ENTER for the map.  R to replay.", 640, 550, 26, GREEN, true);
}

void act5_level2::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBackground)
    {
        window.draw(background);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 180));
        window.draw(tint);
    }
    drawText("LEVEL 5.2  -  ESCAPE CAPACITY", 60, 25, 40, LIGHT);

    if (!net)
    {
        drawText("Could not load assets/levels/level5_2.json (see console). ESC: Map", 60, 120, 28, RED);
        return;
    }

    drawText("Flow: " + to_string(net->totalFlow(source)) + "     Heat: " + to_string(mistakes) + "/" + to_string(MISTAKE_LIMIT) +
        "     |     R: Restart     ESC: Map", 60, 78, 22, GREEN);

    drawRoads();
    drawNodes();
    drawSidePanel();
    drawBottomPanel();
    drawResult();
}