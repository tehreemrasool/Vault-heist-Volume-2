#include "level3screens.h"
#include "cityGraph.h"      // only for drawGraphEdge()
#include <cmath>
#include <iostream>

// =====================================================================
//  MstScreen (shared)
// =====================================================================
MstScreen::~MstScreen()
{
    delete g;
    delete uf;
    delete[] edgeState; delete[] processed; delete[] mstIds;
    delete[] inTree; delete[] scratch; delete[] rootOf; delete[] sizeOf;
}

bool MstScreen::setup(const string& jsonPath, const string& bgPath, int id, int nextId, const string& name)
{
    ownId = id; nextScreen = id; nextLevelId = nextId; levelName = name;

    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");
    if (bgTex.loadFromFile(bgPath))
    {
        hasBg = true;
        bg.setTexture(bgTex);
        bg.setScale(1280.0f / bgTex.getSize().x, 720.0f / bgTex.getSize().y);
    }

    g = LevelLoader::load(jsonPath, info, loadError);
    if (g == nullptr)
    {
        cout << "Level load failed: " << loadError << endl;
        return false;
    }

    int V = g->vertexCount(), E = g->edgeCount();
    edgeState = new int[E > 0 ? E : 1];
    processed = new bool[E > 0 ? E : 1];
    scratch = new int[E > 0 ? E : 1];
    mstIds = new int[V > 0 ? V : 1];
    inTree = new bool[V > 0 ? V : 1];
    rootOf = new int[V > 0 ? V : 1];
    sizeOf = new int[V > 0 ? V : 1];

    if (info.startVertex < 0 || info.startVertex >= V) info.startVertex = 0;

    refK.run(*g);
    refP.run(*g, info.startVertex);
    if (refK.totalWeight() != info.expectedWeight || refP.totalWeight() != info.expectedWeight)
        cout << "WARNING: reference weights differ from JSON (Kruskal " << refK.totalWeight()
        << ", Prim " << refP.totalWeight() << ", JSON " << info.expectedWeight << ")" << endl;
    return true;
}

void MstScreen::resetCommon()
{
    selectedEdge = -1; mistakes = 0;
    won = false; failed = false; demo = false; running = false;
    timer = 0.f; starCount = 0;
    feedback = ""; feedbackColor = GREEN; failText = "";
    res1 = res2 = res3 = res4 = res5 = "";
    mstCount = 0; mstTotal = 0;
    if (g == nullptr) return;

    for (int e = 0; e < g->edgeCount(); e++) { edgeState[e] = 0; processed[e] = false; }
    for (int v = 0; v < g->vertexCount(); v++) inTree[v] = false;
    delete uf;
    uf = new UnionFind(g->vertexCount());
}

void MstScreen::onEnter()
{
    isActive = true;
    nextScreen = ownId;      // must be the level's own ID or gameLoop leaves at once
    resetLevel();
}

void MstScreen::mistake(const string& msg)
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

void MstScreen::correct(const string& msg) { feedback = msg; feedbackColor = GREEN; }

void MstScreen::updateSets()
{
    int V = g->vertexCount();
    for (int i = 0; i < V; i++) { rootOf[i] = uf->find(i); sizeOf[i] = 0; }
    for (int i = 0; i < V; i++) sizeOf[rootOf[i]]++;
}

// Called when the player has V-1 edges: validates with the independent Validator, then scores.
void MstScreen::finalize()
{
    string why;
    bool okTree = Validator::validateSpanningTree(*g, mstIds, mstCount, mstTotal, why);
    bool sorted = Validator::kruskalStepsSorted(*g, refK);
    bool agree = Validator::kruskalMatchesPrim(refK, refP);
    bool matchRef = (mstTotal == info.expectedWeight) && (mstTotal == refK.totalWeight());

    res1 = "Your MST: weight " + to_string(mstTotal) + ", " + to_string(mstCount) + " edges";
    res2 = "Reference answer: weight " + to_string(info.expectedWeight) + ", " +
        to_string(info.expectedEdgeCount) + " edges";
    res3 = string("Validator - spanning tree: ") + (okTree ? "OK" : "FAILED") +
        "     Kruskal sorted order: " + (sorted ? "OK" : "FAILED");
    res4 = string("Kruskal total = Prim total = yours: ") + ((agree && matchRef) ? "YES" : "NO");
    res5 = "MST streets:  ";
    for (int i = 0; i < mstCount; i++)
    {
        const WEdge& ed = g->edge(mstIds[i]);
        res5 += g->label(ed.u) + "-" + g->label(ed.v) + "   ";
    }

    if (!(okTree && sorted && agree && matchRef))
    {
        failed = true; running = false; starCount = 0;
        failText = "Validation failed: " + why;
        return;
    }
    won = true;
    running = false;
    if (demo) starCount = 0;
    else starCount = (mistakes == 0) ? 3 : (mistakes <= 2 ? 2 : 1);
}

bool MstScreen::getResult(int& stars, int& score, int& alarm, int& penalties) const
{
    stars = starCount; score = mstTotal; alarm = mistakes; penalties = mistakes;
    return won;
}

// Distance from the click to every street (segment); ignores clicks that land on a district circle.
int MstScreen::edgeAt(Vector2f p) const
{
    for (int v = 0; v < g->vertexCount(); v++)
    {
        float dx = p.x - g->x(v), dy = p.y - g->y(v);
        if (dx * dx + dy * dy <= RADIUS * RADIUS) return -1;
    }
    int best = -1;
    float bestD = 14.f;
    for (int e = 0; e < g->edgeCount(); e++)
    {
        const WEdge& ed = g->edge(e);
        float ax = g->x(ed.u), ay = g->y(ed.u);
        float dx = g->x(ed.v) - ax, dy = g->y(ed.v) - ay;
        float len2 = dx * dx + dy * dy;
        if (len2 < 1.f) continue;
        float t = ((p.x - ax) * dx + (p.y - ay) * dy) / len2;
        if (t < 0.f) t = 0.f;
        if (t > 1.f) t = 1.f;
        float cx = ax + dx * t - p.x, cy = ay + dy * t - p.y;
        float dist = sqrt(cx * cx + cy * cy);
        if (dist < bestD) { bestD = dist; best = e; }
    }
    return best;
}

// ---------------------------------------------------------------- input
void MstScreen::handleInput()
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
            if (k == Keyboard::R && g != nullptr) { onEnter(); continue; }
            if (k == Keyboard::Enter && won) { nextScreen = nextLevelId; continue; }
        }

        if (g == nullptr || failed) continue;
        if (e.type != Event::MouseButtonPressed || e.mouseButton.button != Mouse::Left) continue;

        Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

        if (won) { nextScreen = nextLevelId; continue; }
        if (restartBtn.contains(click)) { onEnter(); continue; }
        if (running) continue;                       // auto-play in progress

        if (stepBtn.contains(click)) { demo = true; demoStep(); }
        else if (runBtn.contains(click)) { demo = true; running = true; timer = 0.f; }
        else if (clickExtra(click)) {}
        else
        {
            int ed = edgeAt(click);
            if (ed != -1) clickEdge(ed);
        }
    }
}

void MstScreen::update(float dt)
{
    if (won || failed) running = false;
    if (!running) return;
    timer += dt;
    if (timer >= 0.5f)
    {
        timer = 0.f;
        if (!demoStep()) running = false;
    }
}

// ---------------------------------------------------------------- drawing helpers
void MstScreen::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void MstScreen::drawButton(const FloatRect& r, const string& label, Color outline, bool enabled)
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

void MstScreen::drawDashed(Vector2f a, Vector2f b, float thickness, Color color)
{
    Vector2f d = b - a;
    float len = sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.f) return;
    Vector2f u(d.x / len, d.y / len);
    for (float s = 0.f; s < len; s += 20.f)
    {
        float e = s + 12.f;
        if (e > len) e = len;
        drawGraphEdge(window, a + u * s, a + u * e, thickness, color);
    }
}

void MstScreen::drawGraph()
{
    if (!primMode) updateSets();
    int V = g->vertexCount(), E = g->edgeCount();

    // streets
    for (int i = 0; i < E; i++)
    {
        const WEdge& ed = g->edge(i);
        Vector2f a(g->x(ed.u), g->y(ed.u)), b(g->x(ed.v), g->y(ed.v));
        bool candidate = primMode && edgeState[i] == 0 && inTree[ed.u] != inTree[ed.v];
        if (edgeState[i] == 1) drawGraphEdge(window, a, b, 9.f, GREEN);
        else if (edgeState[i] == 2) drawDashed(a, b, 4.f, RED);
        else if (i == selectedEdge) drawGraphEdge(window, a, b, 8.f, GOLD);
        else if (candidate) drawGraphEdge(window, a, b, 6.f, BLUE);
        else drawGraphEdge(window, a, b, 4.f, GREY);
    }

    // cost labels (text suffix OK / X is the second cue besides colour)
    for (int i = 0; i < E; i++)
    {
        const WEdge& ed = g->edge(i);
        Vector2f mid((g->x(ed.u) + g->x(ed.v)) / 2.f, (g->y(ed.u) + g->y(ed.v)) / 2.f);
        bool candidate = primMode && edgeState[i] == 0 && inTree[ed.u] != inTree[ed.v];
        string s = to_string(ed.weight);
        Color outline = GREY;
        if (edgeState[i] == 1) { s += " OK"; outline = GREEN; }
        else if (edgeState[i] == 2) { s += " X"; outline = RED; }
        else if (i == selectedEdge) outline = GOLD;
        else if (candidate) outline = BLUE;

        Text t(s, font, 22);
        FloatRect tb = t.getLocalBounds();
        RectangleShape box(Vector2f(tb.width + 14.f, 28.f));
        box.setOrigin(box.getSize().x / 2.f, 14.f);
        box.setPosition(mid);
        box.setFillColor(Color(8, 16, 22));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(outline);
        window.draw(box);
        drawText(s, mid.x, mid.y, 22, LIGHT, true);
    }

    // districts
    for (int i = 0; i < V; i++)
    {
        Vector2f p(g->x(i), g->y(i));
        Color fill(14, 28, 34), outline = BLUE;
        float th = 3.f;
        string tag;
        if (primMode)
        {
            if (inTree[i]) { fill = TEAL_FILL; outline = TEAL_LINE; th = 5.f; tag = "in tree"; }
            if (i == info.startVertex) { outline = Color::White; tag = "start"; }
        }
        else
        {
            if (sizeOf[rootOf[i]] > 1) { fill = TEAL_FILL; outline = TEAL_LINE; th = 5.f; }
            tag = "set " + to_string(rootOf[i]);
        }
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
}

void MstScreen::drawQuestionPanel()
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

    drawButton(stepBtn, "STEP", GOLD, !running);
    drawButton(runBtn, running ? "RUNNING..." : "RUN", GOLD, !running);
    drawButton(restartBtn, "RESTART", Color(68, 123, 106), true);
    drawExtraControls();
}

void MstScreen::draw()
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

    string status = "Tree weight: " + to_string(mstTotal) + "     Edges: " + to_string(mstCount) + "/" +
        to_string(g->vertexCount() - 1) + "     Mistakes: " + to_string(mistakes) + "/" +
        to_string(maxMistakes);
    if (demo) status += "     [DEMO - no stars]";
    status += "     |     ESC: Map     R: Restart     N: Next level (test)";
    drawText(status, 60, 78, 22, GREEN);

    drawGraph();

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
        drawText(res1, 640, 250, 26, LIGHT, true);
        drawText(res2, 640, 288, 26, LIGHT, true);
        drawText(res3, 640, 326, 26, LIGHT, true);
        drawText(res4, 640, 364, 26, LIGHT, true);
        drawText(res5, 640, 402, 26, LIGHT, true);
        drawText(explainA, 640, 460, 23, GREEN, true);
        drawText(explainB, 640, 490, 23, GREEN, true);
        drawText("Click or ENTER: continue     R: replay     ESC: map", 640, 570, 26, GOLD, true);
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
//  Level 3.1 - Kruskal
// =====================================================================
LevelThreeOne::LevelThreeOne(RenderWindow& win) : MstScreen(win)
{
    setup("assets/levels/level3_1.json", "assets/pictures/level3.1.jpeg", 8, 9,
        "LEVEL 3.1  -  BUILD THE TUNNEL");
    hintText = "Click the next cheapest street, then press ACCEPT or REJECT. (Ties: any cheapest.)";
    explainA = "Kruskal sorts the streets by cost and uses Union-Find to ask whether both ends";
    explainB = "are already connected - so an accepted street can never close a cycle.";
    resetLevel();
}

void LevelThreeOne::resetLevel()
{
    resetCommon();
    feedback = "Find the cheapest street that has not been processed yet.";
    feedbackColor = LIGHT;
}

void LevelThreeOne::clickEdge(int e)
{
    if (edgeState[e] != 0)
    {
        feedback = "That street was already processed.";
        feedbackColor = LIGHT;
        return;
    }
    if (!Validator::kruskalPickValid(*g, processed, e))
    {
        mistake("A cheaper street is still unprocessed.");
        return;
    }
    selectedEdge = e;
    const WEdge& ed = g->edge(e);
    feedback = "Selected " + g->label(ed.u) + "-" + g->label(ed.v) + " (cost " + to_string(ed.weight) +
        "). Same set or different sets?";
    feedbackColor = GOLD;
}

bool LevelThreeOne::applyDecision(int id, bool accept)
{
    const WEdge& ed = g->edge(id);
    if (!Validator::kruskalDecisionCorrect(*g, *uf, id, accept))
    {
        if (accept) mistake("Wrong: both ends are already connected (cycle).");
        else mistake("Wrong: the ends are in different sets - it is needed.");
        return false;
    }
    processed[id] = true;
    string name = g->label(ed.u) + "-" + g->label(ed.v);
    if (accept)
    {
        uf->unite(ed.u, ed.v);
        edgeState[id] = 1;
        mstIds[mstCount++] = id;
        mstTotal += ed.weight;
        correct("Accepted " + name + ": different sets, merged.");
    }
    else
    {
        edgeState[id] = 2;
        correct("Rejected " + name + ": same set, would close a cycle.");
    }
    selectedEdge = -1;
    if (mstCount == g->vertexCount() - 1) finalize();
    return true;
}

bool LevelThreeOne::clickExtra(Vector2f p)
{
    bool acc = acceptBtn.contains(p), rej = rejectBtn.contains(p);
    if (!acc && !rej) return false;
    if (selectedEdge == -1)
    {
        feedback = "Click the next cheapest street first.";
        feedbackColor = LIGHT;
        return true;
    }
    applyDecision(selectedEdge, acc);
    return true;
}

// Step phase 1: select the cheapest unprocessed street (gold). Phase 2: decide it.
bool LevelThreeOne::demoStep()
{
    if (won || failed) return false;
    if (selectedEdge == -1)
    {
        int id = -1;
        for (int i = 0; i < refK.sortedEdgeCount() && id == -1; i++)
            if (edgeState[refK.sortedEdge(i)] == 0) id = refK.sortedEdge(i);
        if (id == -1) return false;
        selectedEdge = id;
        const WEdge& ed = g->edge(id);
        feedback = "STEP: cheapest unprocessed is " + g->label(ed.u) + "-" + g->label(ed.v) + " (cost " +
            to_string(ed.weight) + "). Set " + to_string(uf->find(ed.u)) + " vs set " +
            to_string(uf->find(ed.v)) + ".";
        feedbackColor = GOLD;
        return true;
    }
    int id = selectedEdge;
    const WEdge& ed = g->edge(id);
    applyDecision(id, !uf->connected(ed.u, ed.v));
    return true;
}

string LevelThreeOne::setsText()
{
    int V = g->vertexCount();
    string s = "Sets: ";
    for (int i = 0; i < V; i++)
    {
        if (uf->find(i) != i) continue;
        s += "{ ";
        for (int j = 0; j < V; j++)
            if (uf->find(j) == i) s += g->label(j) + " ";
        s += "}  ";
    }
    return s;
}

void LevelThreeOne::drawStatePanel()
{
    drawText("SORTED STREETS (cheapest first)", 970, 148, 26, GOLD, true);

    int n = refK.sortedEdgeCount();
    float rowH = (n * 24.f > 270.f) ? 270.f / n : 24.f;
    for (int i = 0; i < n; i++)
    {
        int id = refK.sortedEdge(i);
        const WEdge& ed = g->edge(id);
        string st;
        Color col = LIGHT;
        if (edgeState[id] == 1) { st = "ACCEPTED  OK"; col = GREEN; }
        else if (edgeState[id] == 2) { st = "REJECTED  X"; col = RED; }
        else if (id == selectedEdge) { st = "<- CURRENT"; col = GOLD; }
        else if (won) { st = "(not needed)"; col = GREY; }
        else { st = "waiting"; col = GREY; }

        float y = 176.f + i * rowH;
        string row = to_string(i + 1) + ".  " + g->label(ed.u) + " - " + g->label(ed.v) +
            "     cost " + to_string(ed.weight);
        drawText(row, 740, y, 22, col);
        drawText(st, 1000, y, 22, col);
    }

    drawText(setsText(), 740, 452, 21, LIGHT);
    drawText("Components: " + to_string(uf->components()) + "     MST weight: " + to_string(mstTotal) +
        "     Edges: " + to_string(mstCount) + "/" + to_string(g->vertexCount() - 1), 740, 482, 22, GREEN);
}

void LevelThreeOne::drawExtraControls()
{
    bool canAct = (selectedEdge != -1) && !running;
    drawButton(acceptBtn, "ACCEPT  (OK)", GREEN, canAct);
    drawButton(rejectBtn, "REJECT  (X)", RED, canAct);
}

// =====================================================================
//  Level 3.2 - Prim
// =====================================================================
LevelThreeTwo::LevelThreeTwo(RenderWindow& win) : MstScreen(win)
{
    primMode = true;
    setup("assets/levels/level3_2.json", "assets/pictures/level3.2.jpeg", 9, 2,
        "LEVEL 3.2  -  POWER THE DISTRICT");
    hintText = "Click the cheapest street leaving the teal tree (blue streets are the candidates).";
    explainA = "Prim grows a single tree and always adds the cheapest street leaving it;";
    explainB = "by the cut property that street belongs to some minimum spanning tree.";
    resetLevel();
}

void LevelThreeTwo::resetLevel()
{
    resetCommon();
    if (g == nullptr) return;
    inTree[info.startVertex] = true;
    feedback = "The tree starts at district " + g->label(info.startVertex) + ". Pick the cheapest street leaving it.";
    feedbackColor = LIGHT;
}

void LevelThreeTwo::commitEdge(int id)
{
    const WEdge& ed = g->edge(id);
    int nv = inTree[ed.u] ? ed.v : ed.u;
    inTree[nv] = true;
    edgeState[id] = 1;
    mstIds[mstCount++] = id;
    mstTotal += ed.weight;
    selectedEdge = -1;
    correct("Added " + g->label(ed.u) + "-" + g->label(ed.v) + " (cost " + to_string(ed.weight) +
        "): district " + g->label(nv) + " joins the tree.");
    if (mstCount == g->vertexCount() - 1) finalize();
}

void LevelThreeTwo::clickEdge(int e)
{
    const WEdge& ed = g->edge(e);
    if (edgeState[e] != 0)
    {
        feedback = "That street is already in the tree.";
        feedbackColor = LIGHT;
        return;
    }
    if (inTree[ed.u] == inTree[ed.v])
    {
        if (inTree[ed.u]) mistake("Both ends are already in the tree (cycle).");
        else mistake("That street does not touch the tree.");
        return;
    }
    if (!Validator::primPickValid(*g, inTree, e))
    {
        mistake("A cheaper street leaves the tree.");
        return;
    }
    commitEdge(e);
}

// Step phase 1: highlight the cheapest street leaving the tree (gold). Phase 2: add it.
bool LevelThreeTwo::demoStep()
{
    if (won || failed) return false;
    if (selectedEdge == -1)
    {
        int c = PrimRun::frontierEdges(*g, inTree, scratch);
        if (c == 0) return false;
        int best = scratch[0];
        for (int k = 1; k < c; k++)
        {
            const WEdge& a = g->edge(scratch[k]);
            const WEdge& b = g->edge(best);
            if (a.weight < b.weight || (a.weight == b.weight && scratch[k] < best)) best = scratch[k];
        }
        selectedEdge = best;
        const WEdge& ed = g->edge(best);
        feedback = "STEP: cheapest street leaving the tree is " + g->label(ed.u) + "-" + g->label(ed.v) +
            " (cost " + to_string(ed.weight) + ").";
        feedbackColor = GOLD;
        return true;
    }
    commitEdge(selectedEdge);
    return true;
}

void LevelThreeTwo::drawStatePanel()
{
    drawText("PRIM STATE", 970, 148, 26, GOLD, true);

    string tv = "Tree vertices: { ";
    for (int i = 0; i < g->vertexCount(); i++)
        if (inTree[i]) tv += g->label(i) + " ";
    tv += "}";
    drawText(tv, 740, 182, 24, LIGHT);

    drawText("Frontier streets (blue on the map):", 740, 218, 24, GOLD);
    int c = PrimRun::frontierEdges(*g, inTree, scratch);
    if (c == 0) drawText("(none)", 760, 252, 22, GREY);
    for (int k = 0; k < c && k < 7; k++)
    {
        const WEdge& ed = g->edge(scratch[k]);
        bool cur = (scratch[k] == selectedEdge);
        string row = "(" + g->label(ed.u) + " - " + g->label(ed.v) + ")     cost " + to_string(ed.weight);
        if (cur) row += "     <- CURRENT";
        drawText(row, 760, 252.f + k * 26.f, 22, cur ? GOLD : Color(130, 185, 240));
    }

    string ch = "Chosen: ";
    for (int k = 0; k < mstCount; k++)
    {
        const WEdge& ed = g->edge(mstIds[k]);
        ch += g->label(ed.u) + "-" + g->label(ed.v) + "  ";
    }
    drawText(ch, 740, 452, 21, GREEN);
    drawText("Tree weight: " + to_string(mstTotal) + "     Edges: " + to_string(mstCount) + "/" +
        to_string(g->vertexCount() - 1), 740, 482, 22, GREEN);
}