#include "levels.h"
#include "helpers.h"

LevelTwo::LevelTwo(RenderWindow& win)
    : Screen(win), city(nullptr), nextScreen(5), questionType(0), questionCount(0),
    score(0), mistakes(0), startNode(0), orderCount(0), compCount(0), compStep(0), hasCycle(false)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");
    feedbackColor = GREEN;
    newQuestion();
}

LevelTwo::~LevelTwo() { delete city; }

void LevelTwo::onEnter()
{
    isActive = true;
    nextScreen = 5;
    score = 0; mistakes = 0; questionCount = 0;
    feedback = "";
    newQuestion();
}

void LevelTwo::newQuestion()
{
    questionType = questionCount % 4;
    questionCount++;

    delete city;
    city = new CityGraph(V, MAXE);
    FloatRect area(90.f, 170.f, 530.f, 300.f);

    orderCount = 0;
    compStep = 0;
    for (int i = 0; i < V; i++) { visited[i] = false; picked[i] = false; solvedComp[i] = -1; comp[i] = 0; }

    if (questionType == Q_BFS || questionType == Q_DFS)
    {
        city->generateRandom(V + 1 + rand() % 2, area, 105.f);
        startNode = rand() % V;

        if (questionType == Q_BFS)
            city->list.startBFS(startNode);           // player clicks the start node first
        else
        {
            city->list.startDFS(startNode);           // start is already visited
            visited[startNode] = true;
            order[orderCount++] = startNode;
        }
    }
    else if (questionType == Q_COMP)
    {
        int groups = 2 + rand() % 2;                  // 2 or 3 components
        city->generateGroups(groups, 1, area, 100.f);
        compCount = city->list.labelComponents(comp);
    }
    else // Q_CYCLE
    {
        // tree (no cycle) or tree + 1 edge (exactly one cycle)
        city->generateRandom(rand() % 2 ? V - 1 : V, area, 105.f);
        hasCycle = city->list.detectCycle();
    }
}

void LevelTwo::mistake(const string& msg) { mistakes++; feedback = msg; feedbackColor = RED; }
void LevelTwo::correct(const string& msg) { feedback = msg; feedbackColor = GREEN; }

void LevelTwo::submitComponent()
{
    bool ok = true;
    int count = 0;
    for (int i = 0; i < V; i++)
    {
        if (solvedComp[i] != -1) continue;                   // already solved nodes are ignored
        if (picked[i] != (comp[i] == compStep)) ok = false;
        if (picked[i]) count++;
    }
    if (count == 0) ok = false;

    if (!ok) { mistake("Not quite - a component contains every district reachable from each other."); return; }

    for (int i = 0; i < V; i++)
    {
        if (picked[i]) solvedComp[i] = compStep;
        picked[i] = false;
    }
    compStep++;
    if (compStep >= compCount) { score++; correct("All components found!"); newQuestion(); }
    else correct("Correct! Next component.");
}

void LevelTwo::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::N)
        {
            nextScreen = 2;
            continue;
        }

        if (won)
        {
            if ((e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) ||
                (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left))
                nextScreen = 2;
            continue;
        }
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::Escape) nextScreen = 2;
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::Enter && questionType == Q_COMP)
            submitComponent();

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));
            int node = city->getClickedNode(click, RADIUS);

            if (questionType == Q_BFS && node != -1 && !visited[node])
            {
                if (city->list.checkBFS(node))
                {
                    visited[node] = true;
                    order[orderCount++] = node;
                    if (city->list.bfsDone()) { score++; correct("BFS complete!"); newQuestion(); }
                    else correct("Correct.");
                }
                else mistake("BFS must take the node at the FRONT of the queue.");
            }
            else if (questionType == Q_DFS && node != -1 && !visited[node])
            {
                if (city->list.checkDFS(node))
                {
                    visited[node] = true;
                    order[orderCount++] = node;
                    if (city->list.dfsDone()) { score++; correct("DFS complete!"); newQuestion(); }
                    else correct("Correct.");
                }
                else mistake("DFS must go to an unvisited neighbour of the gold node.");
            }
            else if (questionType == Q_COMP)
            {
                if (node != -1 && solvedComp[node] == -1) picked[node] = !picked[node];
                if (FloatRect(1020.f, 605.f, 180.f, 50.f).contains(click)) submitComponent();
            }
            else if (questionType == Q_CYCLE)
            {
                bool yes = FloatRect(80.f, 605.f, 160.f, 50.f).contains(click);
                bool no = FloatRect(260.f, 605.f, 160.f, 50.f).contains(click);
                if (yes || no)
                {
                    if (yes == hasCycle) { score++; correct(hasCycle ? "Correct - there is a cycle." : "Correct - it is a tree, no cycle."); newQuestion(); }
                    else mistake(hasCycle ? "Look again - some streets form a loop." : "No loop exists in this graph.");
                }
            }
        }
        if (score >= WIN_SCORE) won = true;
    }
}

// ---------------------------------------------------------------- drawing
void LevelTwo::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void LevelTwo::drawButton(float x, float y, float w, float h, const string& label, Color outline)
{
    RectangleShape btn(Vector2f(w, h));
    btn.setPosition(x, y);
    btn.setFillColor(Color(26, 54, 64));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(outline);
    window.draw(btn);
    drawText(label, x + w / 2.f, y + h / 2.f, 25, LIGHT, true);
}

void LevelTwo::buildStates(int state[], string tags[]) const
{
    for (int i = 0; i < V; i++) { state[i] = 0; tags[i] = ""; }

    if (questionType == Q_BFS)
    {
        for (int i = 0; i < V; i++) if (visited[i]) state[i] = 1;
        int f = city->list.getQueueFront(), r = city->list.getQueueRear();
        for (int k = f; k <= r; k++)
        {
            int n = city->list.getQueueAt(k);
            state[n] = (k == f) ? 3 : 2;
            tags[n] = "queue";
        }
        for (int k = 0; k < orderCount; k++) tags[order[k]] = to_string(k + 1);
    }
    else if (questionType == Q_DFS)
    {
        for (int i = 0; i < V; i++) if (visited[i]) state[i] = 1;
        int t = city->list.dfsActiveTop();
        for (int k = 0; k <= t; k++) state[city->list.getStackAt(k)] = 2;
        if (t >= 0) state[city->list.getStackAt(t)] = 3;
        for (int k = 0; k < orderCount; k++) tags[order[k]] = to_string(k + 1);
    }
    else if (questionType == Q_COMP)
    {
        for (int i = 0; i < V; i++)
        {
            if (solvedComp[i] != -1) { state[i] = 10 + solvedComp[i]; tags[i] = string(1, 'A' + solvedComp[i]); }
            else if (picked[i]) state[i] = 4;
        }
    }
}

void LevelTwo::drawSidePanel()
{
    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);

    if (questionType == Q_BFS)
    {
        drawText("QUEUE  (front -> back)", 970, 148, 26, GOLD, true);
        int f = city->list.getQueueFront(), r = city->list.getQueueRear();
        for (int k = f; k <= r; k++)
        {
            RectangleShape box(Vector2f(52, 52));
            box.setPosition(740.f + (k - f) * 62.f, 185.f);
            box.setFillColor(k == f ? Color(120, 90, 30) : Color(20, 40, 50));
            box.setOutlineThickness(k == f ? 4.f : 2.f);
            box.setOutlineColor(k == f ? GOLD : Color(70, 140, 220));
            window.draw(box);
            drawText(to_string(city->list.getQueueAt(k)), 740.f + (k - f) * 62.f + 26.f, 211.f, 28, LIGHT, true);
        }
        if (f > r) drawText("(empty)", 740, 195, 24, GREY);

        string o = "Visit order:  ";
        for (int k = 0; k < orderCount; k++) o += to_string(order[k]) + (k + 1 < orderCount ? "  ->  " : "");
        drawText(o, 740, 290, 24, LIGHT);
        drawText("Neighbours are queued in ascending order.", 740, 450, 22, GREEN);
    }
    else if (questionType == Q_DFS)
    {
        drawText("STACK  (top first)", 970, 148, 26, GOLD, true);
        int t = city->list.dfsActiveTop();
        for (int k = t; k >= 0; k--)
        {
            RectangleShape box(Vector2f(120, 38));
            box.setPosition(740.f, 180.f + (t - k) * 42.f);
            box.setFillColor(k == t ? Color(120, 90, 30) : Color(20, 40, 50));
            box.setOutlineThickness(k == t ? 4.f : 2.f);
            box.setOutlineColor(k == t ? GOLD : Color(70, 140, 220));
            window.draw(box);
            drawText(to_string(city->list.getStackAt(k)), 800.f, 199.f + (t - k) * 42.f, 24, LIGHT, true);
        }
        string o = "Visit order:  ";
        for (int k = 0; k < orderCount; k++) o += to_string(order[k]) + (k + 1 < orderCount ? " -> " : "");
        drawText(o, 890, 190, 22, LIGHT);
        drawText("Go to any unvisited neighbour of the gold node.", 890, 400, 21, GREEN);
        drawText("No such neighbour? DFS backtracks by itself.", 890, 430, 21, GREEN);
    }
    else if (questionType == Q_COMP)
    {
        drawText("COMPONENTS FOUND", 970, 148, 26, GOLD, true);
        for (int c = 0; c < compStep; c++)
        {
            string row = string(1, 'A' + c) + " = { ";
            for (int i = 0; i < V; i++) if (solvedComp[i] == c) row += to_string(i) + " ";
            row += "}";
            drawText(row, 760, 195 + c * 50.f, 28, LIGHT);
        }
        drawText("Components are lettered by their lowest district number.", 740, 430, 21, GREEN);
    }
    else
    {
        drawText("CITY STATS", 970, 148, 26, GOLD, true);
        drawText("Districts: " + to_string(V), 760, 200, 28, LIGHT);
        drawText("Streets: " + to_string(city->edgeList.size()), 760, 245, 28, LIGHT);
        drawText("Tip: a connected graph with V-1 streets is a tree.", 740, 430, 21, GREEN);
    }
}

void LevelTwo::drawQuestionPanel()
{
    RectangleShape qBox(Vector2f(1170, 155));
    qBox.setPosition(60, 535);
    qBox.setFillColor(Color(12, 22, 28));
    qBox.setOutlineThickness(2);
    qBox.setOutlineColor(GOLD);
    window.draw(qBox);

    if (!feedback.empty()) drawText(feedback, 700, 575, 22, feedbackColor);

    if (questionType == Q_BFS)
        drawText("Q: BFS from district " + to_string(startNode) + ". Click the district at the FRONT of the queue each step.", 80, 550, 28, LIGHT);
    else if (questionType == Q_DFS)
        drawText("Q: DFS from district " + to_string(startNode) + " (already visited). Click the next district to visit.", 80, 550, 28, LIGHT);
    else if (questionType == Q_COMP)
    {
        drawText(string("Q: Click ALL districts that belong to Component ") + char('A' + compStep) + ", then press Submit.", 80, 550, 28, LIGHT);
        drawText("Selected districts are highlighted in GOLD.", 80, 615, 23, GREEN);
        drawButton(1020, 605, 180, 50, "SUBMIT", GOLD);
    }
    else
    {
        drawText("Q: Does this city contain a CYCLE (a loop of streets)?", 80, 550, 28, LIGHT);
        drawButton(80, 605, 160, 50, "YES", GREEN);
        drawButton(260, 605, 160, 50, "NO", Color(255, 110, 110));
    }
}

void LevelTwo::draw()
{
    window.clear(Color(8, 16, 22));
    drawText("LEVEL 1.2  -  SCOUT THE DISTRICTS", 60, 25, 40, LIGHT);
    if (won)
    {
        int stars = (mistakes == 0) ? 3 : (mistakes <= 3 ? 2 : 1);
        RectangleShape dim(Vector2f(1280, 720));
        dim.setFillColor(Color(0, 0, 0, 200));
        window.draw(dim);
        drawText("LEVEL 1.2 COMPLETE!", 640, 270, 60, GOLD, true);
        drawText("Mistakes: " + to_string(mistakes) + "     Stars: " + to_string(stars) + " / 3", 640, 345, 32, LIGHT, true);
        drawText("Click or press ENTER to return to the map", 640, 400, 28, GREEN, true);
    }
    int state[V];
    string tags[V];
    buildStates(state, tags);
    drawCityGraphStates(window, *city, font, RADIUS, state, tags);

    drawSidePanel();
    drawQuestionPanel();
    drawText("Score: " + to_string(score) + "/" + to_string(WIN_SCORE) + "     Mistakes: " + to_string(mistakes) + "     |     ESC: Map     |     N: Next level (test)", 60, 78, 22, GREEN);
}