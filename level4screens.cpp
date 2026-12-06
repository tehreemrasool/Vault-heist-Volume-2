#include "level4screens.h"
#include <cmath>
#include <iostream>

// =====================================================================
//  SequenceScreen (shared)
// =====================================================================
SequenceScreen::~SequenceScreen() { delete g; }

void SequenceScreen::setup(const string& jsonPath, const string& bgPath,
    int id, int nextId, const string& name)
{
    path = jsonPath;
    ownId = id; nextScreen = id; nextLevelId = nextId; levelName = name;

    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");
    if (bgTex.loadFromFile(bgPath))
    {
        hasBg = true;
        bg.setTexture(bgTex);
        bg.setScale(1280.0f / bgTex.getSize().x, 720.0f / bgTex.getSize().y);
    }
}
void SequenceScreen::onEnter()
{
    isActive = true;
    nextScreen = ownId;      // must be the level's own ID or gameLoop leaves at once
    restartAll();
}
void SequenceScreen::restartAll()
{
    mistakes = 0; won = false; failed = false; demo = false; running = false; waitNext = false;
    timer = 0.f; starCount = 0; cur = 0;
    feedback = ""; feedbackColor = GREEN; failText = "";
    resCount = 0;
    loadMap(0);
}

void SequenceScreen::loadMap(int k)
{
    delete g;
    g = nullptr;
    g = LevelLoader::load(path, info, loadError, k, mapTotal);
    if (g == nullptr)
    {
        cout << "Level load failed: " << loadError << endl;
        return;
    }
    if (g->vertexCount() > MAXV)
    {
        loadError = "too many vertices (max 16)";
        delete g; g = nullptr;
        return;
    }
    startMap();
}

void SequenceScreen::advanceMap()
{
    waitNext = false;
    cur++;
    feedback = "";
    loadMap(cur);
}

void SequenceScreen::mapDone()
{
    if (cur + 1 < MAPS)
    {
        waitNext = true;
        feedback = "Map solved! Click or press ENTER for the next map.";
        feedbackColor = GOLD;
        return;
    }
    won = true;
    running = false;
    if (demo) starCount = 0;
    else starCount = (mistakes == 0) ? 3 : (mistakes <= 2 ? 2 : 1);
}

void SequenceScreen::failMap(const string& why)
{
    failed = true; running = false; starCount = 0;
    failText = "Validation failed: " + why;
}

void SequenceScreen::mistake(const string& msg)
{
    mistakes++;
    feedback = msg + " (+1 mistake)";
    feedbackColor = RED;
    if (mistakes >= maxMistakes)
    {
        failed = true; running = false; starCount = 0;
        failText = "Too many mistakes - the alarm sounds.";
    }
}

void SequenceScreen::correct(const string& msg) { feedback = msg; feedbackColor = GREEN; }

void SequenceScreen::addResult(const string& s)
{
    if (resCount < 8) resLine[resCount++] = s;
}

bool SequenceScreen::getResult(int& stars, int& score, int& alarm, int& penalties) const
{
    stars = starCount; score = won ? MAPS : cur; alarm = mistakes; penalties = mistakes;
    return won;
}

int SequenceScreen::vertexAt(Vector2f p) const
{
    for (int i = 0; i < g->vertexCount(); i++)
    {
        float dx = p.x - g->x(i), dy = p.y - g->y(i);
        if (dx * dx + dy * dy <= RADIUS * RADIUS) return i;
    }
    return -1;
}

// One STEP: advances past a solved map, or lets the level do one algorithm move.
bool SequenceScreen::stepOnce()
{
    if (won || failed) return false;
    if (waitNext) { advanceMap(); return true; }
    return demoStep();
}

// ---------------------------------------------------------------- input
void SequenceScreen::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;

        if (e.type == Event::KeyPressed)
        {
            Keyboard::Key k = e.key.code;
            if (k == Keyboard::Escape || k == Keyboard::BackSpace) { nextScreen = 2; continue; }
            if (k == Keyboard::N) { nextScreen = nextLevelId; continue; }
            if (k == Keyboard::R) { restartAll(); continue; }
            if (k == Keyboard::Enter)
            {
                if (won) nextScreen = nextLevelId;
                else if (waitNext && !failed) advanceMap();
                continue;
            }
        }

        if (g == nullptr || failed) continue;
        if (e.type != Event::MouseButtonPressed || e.mouseButton.button != Mouse::Left) continue;

        Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

        if (won) { nextScreen = nextLevelId; continue; }
        if (restartBtn.contains(click)) { restartAll(); continue; }
        if (waitNext) { advanceMap(); continue; }
        if (running) continue;                       // auto-play in progress

        if (stepBtn.contains(click)) { demo = true; stepOnce(); }
        else if (runBtn.contains(click)) { demo = true; running = true; timer = 0.f; }
        else if (clickExtra(click)) {}
        else
        {
            int v = vertexAt(click);
            if (v != -1) clickVertex(v);
        }
    }
}

void SequenceScreen::update(float dt)
{
    if (won || failed) running = false;
    if (!running) return;
    timer += dt;
    float need = waitNext ? 1.6f : 0.6f;     // linger on a solved map so the result can be seen
    if (timer >= need)
    {
        timer = 0.f;
        if (!stepOnce()) running = false;
    }
}

// ---------------------------------------------------------------- drawing helpers
void SequenceScreen::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void SequenceScreen::drawButton(const FloatRect& r, const string& label, Color outline, bool enabled)
{
    Vector2f m = window.mapPixelToCoords(Mouse::getPosition(window));
    bool hover = enabled && r.contains(m);
    RectangleShape btn(Vector2f(r.width, r.height));
    btn.setPosition(r.left, r.top);
    btn.setFillColor(hover ? Color(26, 54, 64) : Color(20, 40, 50));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(enabled ? outline : GREY);
    window.draw(btn);
    drawText(label, r.left + r.width / 2.f, r.top + r.height / 2.f, 24, enabled ? LIGHT : GREY, true);
}

void SequenceScreen::drawSeg(Vector2f a, Vector2f b, float thickness, Color color)
{
    Vector2f d = b - a;
    RectangleShape line(Vector2f(sqrt(d.x * d.x + d.y * d.y), thickness));
    line.setOrigin(0, thickness / 2.f);
    line.setPosition(a);
    line.setRotation(atan2(d.y, d.x) * 180.f / 3.14159265f);
    line.setFillColor(color);
    window.draw(line);
}

void SequenceScreen::drawDashed(Vector2f a, Vector2f b, float thickness, Color color)
{
    Vector2f d = b - a;
    float len = sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.f) return;
    Vector2f u(d.x / len, d.y / len);
    for (float s = 0.f; s < len; s += 20.f)
    {
        float e = s + 12.f;
        if (e > len) e = len;
        drawSeg(a + u * s, a + u * e, thickness, color);
    }
}

// Triangle pointing at b, stopping just outside b's circle.
void SequenceScreen::drawArrowHead(Vector2f a, Vector2f b, Color color)
{
    Vector2f d = b - a;
    float len = sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.f) return;
    Vector2f u(d.x / len, d.y / len);
    Vector2f n(-u.y, u.x);
    Vector2f tip = b - u * (RADIUS + 4.f);
    Vector2f back = tip - u * 20.f;
    ConvexShape head(3);
    head.setPoint(0, tip);
    head.setPoint(1, back + n * 10.f);
    head.setPoint(2, back - n * 10.f);
    head.setFillColor(color);
    window.draw(head);
}

void SequenceScreen::drawVertex(int i, Color fill, Color outline, float th, const string& tag)
{
    Vector2f p = pos(i);
    CircleShape c(RADIUS);
    c.setOrigin(RADIUS, RADIUS);
    c.setPosition(p);
    c.setFillColor(fill);
    c.setOutlineThickness(th);
    c.setOutlineColor(outline);
    window.draw(c);
    drawText(g->label(i), p.x, p.y, 26, LIGHT, true);
    if (!tag.empty()) drawText(tag, p.x, p.y + RADIUS + 16.f, 20, LIGHT, true);
}

void SequenceScreen::drawQuestionPanel()
{
    RectangleShape qBox(Vector2f(1170, 155));
    qBox.setPosition(60, 535);
    qBox.setFillColor(Color(12, 22, 28, 120));
    qBox.setOutlineThickness(2);
    qBox.setOutlineColor(GOLD);
    window.draw(qBox);

    drawText(info.mission, 80, 546, 24, LIGHT);
    drawText(hintText, 80, 578, 22, GREEN);
    if (!feedback.empty()) drawText(feedback, 80, 612, 22, feedbackColor);

    drawButton(stepBtn, waitNext ? "NEXT MAP" : "STEP", GOLD, !running);
    drawButton(runBtn, running ? "RUNNING..." : "RUN", GOLD, !running);
    drawButton(restartBtn, "RESTART", Color(68, 123, 106), true);
    drawExtraControls();
}

void SequenceScreen::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBg)
    {
        window.draw(bg);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 165));
        window.draw(tint);
    }

    drawText(levelName, 60, 25, 40, LIGHT);

    if (g == nullptr)
    {
        drawText("Could not load level: " + loadError, 60, 150, 28, RED);
        drawText("Check assets/levels and press ESC to return to the map.", 60, 200, 24, GREEN);
        return;
    }

    // mistake indicator (filled red box with X = mistake made)
    drawText("MISTAKES", 960, 36, 22, LIGHT);
    for (int i = 0; i < maxMistakes; i++)
    {
        RectangleShape pip(Vector2f(22, 22));
        pip.setPosition(1070.f + i * 32.f, 36.f);
        pip.setFillColor(i < mistakes ? RED : Color(20, 40, 50));
        pip.setOutlineThickness(2);
        pip.setOutlineColor(RED);
        window.draw(pip);
        if (i < mistakes) drawText("X", 1070.f + i * 32.f + 11.f, 47.f, 20, Color(8, 16, 22), true);
    }

    string status = "Map: " + to_string(cur + 1) + "/" + to_string(MAPS) +
        "     Mistakes: " + to_string(mistakes) + "/" + to_string(maxMistakes);
    if (demo) status += "     [DEMO - no stars]";
    status += "     |     ESC: Map     R: Restart     N: Next level (test)";
    drawText(status, 60, 78, 22, GREEN);

    drawBoard();

    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28, 120));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);
    drawStatePanel();

    drawQuestionPanel();

    if (won)
    {
        RectangleShape dim(Vector2f(1280, 720));
        dim.setFillColor(Color(0, 0, 0, 205));
        window.draw(dim);
        drawText("LEVEL " + info.level + " COMPLETE!", 640, 120, 56, GOLD, true);
        string starLine;
        if (demo) starLine = "Demo run - no stars awarded (play it yourself to earn stars)";
        else starLine = "Stars: " + to_string(starCount) + " / 3     Mistakes: " + to_string(mistakes);
        drawText(starLine, 640, 190, 30, LIGHT, true);
        for (int i = 0; i < resCount; i++) drawText(resLine[i], 640, 250.f + i * 40.f, 25, LIGHT, true);
        drawText(explainA, 640, 500, 23, GREEN, true);
        drawText(explainB, 640, 530, 23, GREEN, true);
        drawText("Click or ENTER: continue     R: replay     ESC: map", 640, 600, 26, GOLD, true);
    }
    else if (failed)
    {
        RectangleShape dim(Vector2f(1280, 720));
        dim.setFillColor(Color(0, 0, 0, 210));
        window.draw(dim);
        drawText("MISTAKE LIMIT REACHED!", 640, 270, 56, RED, true);
        drawText(failText, 640, 340, 28, LIGHT, true);
        drawText("0 stars. Press R to restart or ESC for the map.", 640, 390, 28, LIGHT, true);
    }
}

// =====================================================================
//  Level 4.1 - Kahn topological sort
// =====================================================================
LevelFourOne::LevelFourOne(RenderWindow& win) : SequenceScreen(win)
{
    setup("assets/levels/level4_1.json", "assets/pictures/level4.1.jpeg", 10, 11, "LEVEL 4.1  -  SCHEDULE THE HEIST");
    hintText = "Click a district with in 0 (nothing waiting on it), or press IMPOSSIBLE.";
    explainA = "Kahn repeatedly removes a district whose prerequisites are all done (indegree 0).";
    explainB = "If districts remain but none is free, they lie on a directed cycle: no valid order.";
}

void LevelFourOne::startMap()
{
    int V = g->vertexCount();
    if (!ref.run(*g))
    {
        loadError = "Level 4.1 needs every street to be directed";
        cout << loadError << endl;
        delete g; g = nullptr;
        return;
    }
    if (info.expectedFlag != -1 && (info.expectedFlag == 1) != ref.isDag())
        cout << "WARNING: JSON 'possible' differs from Kahn's result" << endl;

    TopoRun::indegrees(*g, indegLeft);
    for (int i = 0; i < V; i++) { removed[i] = false; orderNum[i] = 0; }
    orderCount = 0;
    declaredImpossible = false;
    feedback = "Map " + to_string(cur + 1) + " of " + to_string(MAPS) + ": schedule the jobs.";
    feedbackColor = LIGHT;
}

int LevelFourOne::freeCount() const
{
    int c = 0;
    for (int i = 0; i < g->vertexCount(); i++)
        if (!removed[i] && indegLeft[i] == 0) c++;
    return c;
}

void LevelFourOne::removeVertex(int v)
{
    removed[v] = true;
    orderNum[v] = orderCount + 1;
    order[orderCount++] = v;
    for (const WAdjNode* n = g->neighbors(v); n != nullptr; n = n->next) indegLeft[n->to]--;
    correct("Scheduled district " + g->label(v) + ": its outgoing streets are removed.");
    if (orderCount == g->vertexCount()) finishDag();
}

void LevelFourOne::clickVertex(int v)
{
    if (removed[v])
    {
        feedback = "That district is already scheduled.";
        feedbackColor = LIGHT;
        return;
    }
    if (!GraphValidator::topoPickValid(*g, removed, v))
    {
        mistake("District " + g->label(v) + " still waits on an unscheduled district.");
        return;
    }
    removeVertex(v);
}

void LevelFourOne::declareImpossible()
{
    if (freeCount() > 0)
    {
        mistake("Not yet: some district is still free.");
        return;
    }
    declaredImpossible = true;

    bool cyc = GraphValidator::hasDirectedCycle(*g);
    bool agree = GraphValidator::topoMatchesCycleCheck(*g, ref);
    bool sameCount = (orderCount == ref.orderCount());
    bool expOk = (info.expectedFlag != 1);

    string stuck;
    for (int i = 0; i < g->vertexCount(); i++)
        if (!removed[i]) stuck += g->label(i) + " ";

    addResult("Map " + to_string(cur + 1) + " - " + info.title + ": NO valid order. Scheduled " +
        to_string(orderCount) + ", stuck: " + stuck);
    addResult(string("Validator - DFS finds a directed cycle: ") + (cyc ? "YES" : "NO") +
        "     Kahn count matches: " + (sameCount ? "YES" : "NO"));

    if (!(cyc && agree && sameCount && expOk))
    {
        failMap("claimed impossible but the checks disagree");
        return;
    }
    mapDone();
}

void LevelFourOne::finishDag()
{
    string why;
    bool ok = GraphValidator::validateTopoOrder(*g, order, orderCount, why);
    bool agree = GraphValidator::topoMatchesCycleCheck(*g, ref);
    bool expOk = (info.expectedFlag != 0);

    string o;
    for (int i = 0; i < orderCount; i++) o += g->label(order[i]) + " ";
    addResult("Map " + to_string(cur + 1) + " - " + info.title + ": order  " + o);
    addResult(string("Validator - every street goes forward: ") + (ok ? "OK" : "FAILED") +
        "     DFS finds no cycle: " + (agree ? "OK" : "FAILED"));

    if (!(ok && agree && expOk))
    {
        failMap(ok ? "order accepted but the cycle check disagrees" : why);
        return;
    }
    mapDone();
}

// STEP: schedule the first district (in reference order) that is not scheduled yet;
// if nothing is left but the map is not finished, declare IMPOSSIBLE.
bool LevelFourOne::demoStep()
{
    if (won || failed) return false;
    for (int i = 0; i < ref.orderCount(); i++)
    {
        if (!removed[ref.orderAt(i)])
        {
            removeVertex(ref.orderAt(i));
            return true;
        }
    }
    declareImpossible();
    return true;
}

void LevelFourOne::drawBoard()
{
    int V = g->vertexCount();

    for (int i = 0; i < g->edgeCount(); i++)
    {
        const WEdge& e = g->edge(i);
        Vector2f a = pos(e.u), b = pos(e.v);
        if (declaredImpossible && !removed[e.u] && !removed[e.v])
        {
            drawDashed(a, b, 5.f, RED);              // dashed red = inside the stuck region
            drawArrowHead(a, b, RED);
        }
        else if (removed[e.u])
        {
            drawSeg(a, b, 4.f, TEAL_LINE);           // source already scheduled
            drawArrowHead(a, b, TEAL_LINE);
        }
        else
        {
            drawSeg(a, b, 4.f, GREY);
            drawArrowHead(a, b, LIGHT);
        }
    }

    for (int i = 0; i < V; i++)
    {
        Color fill(14, 28, 34), outline = BLUE;
        float th = 3.f;
        string tag;
        if (removed[i])
        {
            fill = TEAL_FILL; outline = TEAL_LINE; th = 5.f;
            tag = "#" + to_string(orderNum[i]);
        }
        else if (declaredImpossible)
        {
            outline = RED; th = 5.f; tag = "stuck";
        }
        else
        {
            tag = "in " + to_string(indegLeft[i]);
            if (indegLeft[i] == 0) { th = 6.f; tag += " free"; }
        }
        drawVertex(i, fill, outline, th, tag);
    }
}

void LevelFourOne::drawStatePanel()
{
    int V = g->vertexCount();
    drawText("KAHN STATE", 970, 148, 26, GOLD, true);
    drawText("district  :  jobs still waiting (indegree)", 740, 176, 22, GOLD);

    float rowH = (V * 26.f > 190.f) ? 190.f / V : 26.f;
    for (int i = 0; i < V; i++)
    {
        string st;
        Color col;
        if (removed[i]) { st = "done  #" + to_string(orderNum[i]); col = GREEN; }
        else if (declaredImpossible) { st = "STUCK  X"; col = RED; }
        else if (indegLeft[i] == 0) { st = "FREE"; col = Color(130, 185, 240); }
        else { st = "waiting"; col = GREY; }
        float y = 204.f + i * rowH;
        drawText(g->label(i) + "   :   in " + to_string(indegLeft[i]), 740, y, 22, col);
        drawText(st, 1000, y, 22, col);
    }

    string fr = "Free now: { ";
    for (int i = 0; i < V; i++)
        if (!removed[i] && indegLeft[i] == 0) fr += g->label(i) + " ";
    fr += "}";
    drawText(fr, 740, 410, 22, LIGHT);

    string o = "Order so far: ";
    for (int i = 0; i < orderCount; i++) o += g->label(order[i]) + " ";
    drawText(o, 740, 440, 22, LIGHT);
    drawText("Scheduled: " + to_string(orderCount) + "/" + to_string(V), 740, 474, 22, GREEN);
}

void LevelFourOne::drawExtraControls()
{
    drawButton(impossibleBtn, "IMPOSSIBLE  (X)", RED, !running && !waitNext);
}

bool LevelFourOne::clickExtra(Vector2f p)
{
    if (!impossibleBtn.contains(p)) return false;
    declareImpossible();
    return true;
}

// =====================================================================
//  Level 4.2 - Bipartite BFS two-colouring
// =====================================================================
LevelFourTwo::LevelFourTwo(RenderWindow& win) : SequenceScreen(win)
{
    setup("assets/levels/level4_2.json", "assets/pictures/level4.2.jpeg", 11, 2, "LEVEL 4.2  -  CREW ASSIGNMENT");
    hintText = "Click a district, then TEAM A, TEAM B or CONFLICT. District 0 is Team A.";
    explainA = "BFS two-colouring gives each new neighbour the opposite team of the district that found it.";
    explainB = "A district with neighbours in both teams closes an odd cycle: the graph is not bipartite.";
}

void LevelFourTwo::startMap()
{
    int V = g->vertexCount();
    ref.run(*g);
    if (info.expectedFlag != -1 && (info.expectedFlag == 1) != ref.bipartite())
        cout << "WARNING: JSON 'bipartite' differs from the BFS result" << endl;

    for (int i = 0; i < V; i++) color[i] = -1;
    color[0] = 0;                 // BFS root starts in Team A
    assigned = 1;
    selected = -1;
    conflictFound = false;
    conflictVertex = -1;
    demoPos = 0;
    feedback = "Map " + to_string(cur + 1) + " of " + to_string(MAPS) + ": district 0 is in Team A.";
    feedbackColor = LIGHT;
}

// A district may be handled next if it touches an assigned district, or - when no
// unassigned district touches one (a whole component is finished) - if it starts a new component.
bool LevelFourTwo::pickable(int v) const
{
    if (color[v] != -1) return false;
    if (GraphValidator::colourClash(*g, color, v, 0) != -1 ||
        GraphValidator::colourClash(*g, color, v, 1) != -1) return true;
    for (int u = 0; u < g->vertexCount(); u++)
        if (color[u] == -1 &&
            (GraphValidator::colourClash(*g, color, u, 0) != -1 ||
                GraphValidator::colourClash(*g, color, u, 1) != -1)) return false;
    return true;
}

bool LevelFourTwo::inProofEdge(int e) const
{
    if (!conflictFound || ref.bipartite()) return false;
    const WEdge& ed = g->edge(e);
    int n = ref.cycleLength();
    for (int i = 0; i < n; i++)
    {
        int a = ref.cycleVertex(i), b = ref.cycleVertex((i + 1) % n);
        if ((a == ed.u && b == ed.v) || (a == ed.v && b == ed.u)) return true;
    }
    return false;
}

bool LevelFourTwo::inProofVertex(int v) const
{
    if (!conflictFound || ref.bipartite()) return false;
    for (int i = 0; i < ref.cycleLength(); i++)
        if (ref.cycleVertex(i) == v) return true;
    return false;
}

string LevelFourTwo::teamList(int c) const
{
    string s = "{ ";
    for (int i = 0; i < g->vertexCount(); i++)
        if (color[i] == c) s += g->label(i) + " ";
    return s + "}";
}

string LevelFourTwo::neighbourList(int v, int c) const
{
    string s = "{ ";
    for (const WAdjNode* n = g->neighbors(v); n != nullptr; n = n->next)
        if (color[n->to] == c) s += g->label(n->to) + " ";
    return s + "}";
}

void LevelFourTwo::clickVertex(int v)
{
    if (color[v] != -1)
    {
        feedback = "District " + g->label(v) + " is already in a team.";
        feedbackColor = LIGHT;
        return;
    }
    selected = v;
    feedback = "Selected district " + g->label(v) + ". Check its neighbours' teams.";
    feedbackColor = GOLD;
}

void LevelFourTwo::assignTeam(int c)
{
    if (selected == -1)
    {
        feedback = "Click a district first.";
        feedbackColor = LIGHT;
        return;
    }
    int v = selected;
    if (!pickable(v))
    {
        mistake("Spread outward: pick a district next to an assigned one.");
        return;
    }
    bool hasA = GraphValidator::colourClash(*g, color, v, 0) != -1;
    bool hasB = GraphValidator::colourClash(*g, color, v, 1) != -1;
    if (hasA && hasB)
    {
        mistake("Neighbours in BOTH teams - neither works. It is a CONFLICT.");
        return;
    }
    if ((c == 0 && hasA) || (c == 1 && hasB))
    {
        mistake("A neighbour is already in that team.");
        return;
    }
    color[v] = c;
    assigned++;
    selected = -1;
    correct(string("District ") + g->label(v) + " joins Team " + (c == 0 ? "A." : "B."));
    if (assigned == g->vertexCount()) finishBipartite();
}

void LevelFourTwo::declareConflict()
{
    if (selected == -1)
    {
        feedback = "Click a district first.";
        feedbackColor = LIGHT;
        return;
    }
    int v = selected;
    if (!pickable(v))
    {
        mistake("Spread outward: pick a district next to an assigned one.");
        return;
    }
    bool hasA = GraphValidator::colourClash(*g, color, v, 0) != -1;
    bool hasB = GraphValidator::colourClash(*g, color, v, 1) != -1;
    if (!(hasA && hasB))
    {
        mistake("No conflict here: this district can still join a team.");
        return;
    }
    conflictFound = true;
    conflictVertex = v;
    selected = -1;
    finishConflict();
}

void LevelFourTwo::finishBipartite()
{
    string why;
    bool ok = GraphValidator::validateColoring(*g, color, why);
    bool agree = ref.bipartite();
    bool expOk = (info.expectedFlag != 0);

    addResult("Map " + to_string(cur + 1) + " - " + info.title + ": bipartite.  Team A " +
        teamList(0) + "   Team B " + teamList(1));
    addResult(string("Validator - no street joins two districts of one team: ") + (ok ? "OK" : "FAILED") +
        "     BFS agrees: " + (agree ? "YES" : "NO"));

    if (!(ok && agree && expOk))
    {
        failMap(ok ? "colouring accepted but BFS found a conflict" : why);
        return;
    }
    mapDone();
}

void LevelFourTwo::finishConflict()
{
    string why = "BFS found no conflict";
    bool notBip = !ref.bipartite();
    bool ok = notBip && GraphValidator::validateOddCycle(*g, ref.cycleVertices(), ref.cycleLength(), why);
    bool expOk = (info.expectedFlag != 1);

    string cyc;
    if (notBip)
        for (int i = 0; i < ref.cycleLength(); i++)
            cyc += g->label(ref.cycleVertex(i)) + (i + 1 < ref.cycleLength() ? "-" : "");

    addResult("Map " + to_string(cur + 1) + " - " + info.title + ": NOT bipartite. Conflict at district " +
        g->label(conflictVertex) + ".");
    addResult("Odd cycle proof: " + cyc + " (length " + to_string(ref.cycleLength()) + ")   Validator: " +
        (ok ? "OK" : "FAILED"));

    if (!(ok && expOk))
    {
        failMap(ok ? "JSON says this map is bipartite" : why);
        return;
    }
    mapDone();
}

// STEP phase 1: select the next district in the reference BFS discovery order.
// STEP phase 2: apply the correct decision (team, or conflict).
bool LevelFourTwo::demoStep()
{
    if (won || failed) return false;

    if (selected != -1 && !pickable(selected)) selected = -1;

    if (selected == -1)
    {
        while (demoPos < ref.stepTotal() &&
            (ref.step(demoPos).conflict || color[ref.step(demoPos).vertex] != -1)) demoPos++;
        if (demoPos >= ref.stepTotal()) return false;
        selected = ref.step(demoPos).vertex;
        feedback = "STEP: next BFS district is " + g->label(selected) + ". Look at its neighbours.";
        feedbackColor = GOLD;
        return true;
    }

    bool hasA = GraphValidator::colourClash(*g, color, selected, 0) != -1;
    bool hasB = GraphValidator::colourClash(*g, color, selected, 1) != -1;
    if (hasA && hasB) declareConflict();
    else assignTeam(hasA ? 1 : 0);
    return true;
}

void LevelFourTwo::drawBoard()
{
    int V = g->vertexCount();

    for (int i = 0; i < g->edgeCount(); i++)
    {
        const WEdge& e = g->edge(i);
        Vector2f a = pos(e.u), b = pos(e.v);
        if (inProofEdge(i))
        {
            drawDashed(a, b, 6.f, RED);              // dashed red + X = part of the odd cycle
            Vector2f mid((a.x + b.x) / 2.f, (a.y + b.y) / 2.f);
            RectangleShape box(Vector2f(28.f, 28.f));
            box.setOrigin(14.f, 14.f);
            box.setPosition(mid);
            box.setFillColor(Color(8, 16, 22));
            box.setOutlineThickness(2.f);
            box.setOutlineColor(RED);
            window.draw(box);
            drawText("X", mid.x, mid.y, 22, RED, true);
        }
        else drawSeg(a, b, 4.f, GREY);
    }

    for (int i = 0; i < V; i++)
    {
        Color fill(14, 28, 34), outline = BLUE;
        float th = 3.f;
        string tag;
        if (color[i] == 0) { fill = Color(35, 95, 80); outline = GREEN; th = 5.f; tag = "Team A"; }
        else if (color[i] == 1) { fill = Color(90, 60, 130); outline = Color(190, 150, 255); th = 5.f; tag = "Team B"; }
        else if (pickable(i)) th = 6.f;                       // thick blue = can be handled next

        if (inProofVertex(i)) { outline = RED; th = 6.f; }
        if (i == conflictVertex) tag = "CONFLICT";
        if (i == selected) { outline = GOLD; th = 7.f; }
        drawVertex(i, fill, outline, th, tag);
    }
}

void LevelFourTwo::drawStatePanel()
{
    int V = g->vertexCount();
    drawText("BIPARTITE STATE", 970, 148, 26, GOLD, true);
    drawText("Team A:  " + teamList(0), 740, 190, 26, GREEN);
    drawText("Team B:  " + teamList(1), 740, 226, 26, Color(190, 150, 255));
    drawText("Unassigned:  " + teamList(-1), 740, 262, 26, LIGHT);

    if (selected != -1)
    {
        drawText("Inspecting district " + g->label(selected) + ":", 740, 320, 24, GOLD);
        drawText("neighbours in Team A:  " + neighbourList(selected, 0), 760, 352, 22, LIGHT);
        drawText("neighbours in Team B:  " + neighbourList(selected, 1), 760, 380, 22, LIGHT);
    }
    else drawText("Click a district to inspect its neighbours.", 740, 330, 22, GREY);

    drawText("Assigned: " + to_string(assigned) + "/" + to_string(V), 740, 452, 22, GREEN);
    if (conflictFound)
        drawText("Conflict proven at district " + g->label(conflictVertex), 740, 482, 22, RED);
}

void LevelFourTwo::drawExtraControls()
{
    bool canAct = (selected != -1) && !running && !waitNext;
    drawButton(teamABtn, "TEAM A", GREEN, canAct);
    drawButton(teamBBtn, "TEAM B", Color(190, 150, 255), canAct);
    drawButton(conflictBtn, "CONFLICT  (X)", RED, canAct);
}

bool LevelFourTwo::clickExtra(Vector2f p)
{
    if (teamABtn.contains(p)) { assignTeam(0); return true; }
    if (teamBBtn.contains(p)) { assignTeam(1); return true; }
    if (conflictBtn.contains(p)) { declareConflict(); return true; }
    return false;
}