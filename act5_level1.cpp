#include <cmath>
#include "levels.h"
#include "levelLoader.h"

act5_level1::act5_level1(RenderWindow& win)
    : Screen(win), city(nullptr), nextScreen(12)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    if (backgroundTexture.loadFromFile("assets/pictures/act5level1.jfif"))
    {
        hasBackground = true;
        background.setTexture(backgroundTexture);
        background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);
    }
    feedbackColor = GREEN;
    newQuestion();
}

act5_level1::~act5_level1() { delete city; }

void act5_level1::onEnter()
{
    isActive = true;
    nextScreen = 12;
    score = mistakes = questionCount = 0;
    won = failed = false;
    bridgeRef = articulationRef = "";
    newQuestion();
}

void act5_level1::say(const string& msg, Color c) { feedback = msg; feedbackColor = c; }

void act5_level1::mistake(const string& msg)
{
    mistakes++;
    say(msg + " (+1 Heat)", RED);
    if (mistakes >= MISTAKE_LIMIT) failed = true;
}
void act5_level1::newQuestion()
{
    char type[32] = "bridge";
    delete city;
    city = loadQuestionGraph("assets/levels/level5_1.json", questionCount, V,
        type, 32, startNode, winScore, totalQuestions);
    questionCount++;
    if (!city) return;

    questionType = (strcmp(type, "articulation") == 0) ? Q_ARTICULATION : Q_BRIDGE;
    answered = false;
    remA = remB = -1;
    partsAfter = 0;
    for (int i = 0; i < V; i++) comp[i] = 0;

    baseParts = city->list.labelComponents(comp);
    if (questionType == Q_BRIDGE)
    {
        Edge b = city->list.findBridge();
        refA = b.u; refB = b.v;
        if (refA == -1) cout << "level5_1.json: this graph has no bridge" << endl;
        say("Find the road that holds the city together.", GREEN);
    }
    else
    {
        refA = city->list.findArticulationPoint(); refB = -1;
        if (refA == -1) cout << "level5_1.json: this graph has no articulation point" << endl;
        say("Find the district that holds the city together.", GREEN);
    }
}

int act5_level1::partsWithout(int a, int b, bool wholeDistrict, int outComp[])
{
    Graph rest(V);
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        if (wholeDistrict) { if (e.u == a || e.v == a) continue; }
        else if ((e.u == a && e.v == b) || (e.u == b && e.v == a)) continue;
        rest.addTwoDirection(e.u, e.v);
    }
    int count = rest.labelComponents(outComp);
    if (!wholeDistrict) return count;

    int own = outComp[a];
    for (int i = 0; i < V; i++)
        if (outComp[i] > own) outComp[i]--;
    outComp[a] = 0;
    return count - 1;
}

void act5_level1::tryBridge(int edgeIndex)
{
    Edge e = city->edgeList.get(edgeIndex);
    int parts = partsWithout(e.u, e.v, false, comp);
    if (parts > baseParts)
    {
        answered = true;
        remA = e.u; remB = e.v;
        partsAfter = parts;
        score++;
        if (bridgeRef.empty() && refA != -1) bridgeRef = to_string(refA) + " - " + to_string(refB);
        say("Correct! Removing road " + to_string(e.u) + " - " + to_string(e.v) + " splits the city in " + to_string(parts) + ".", GREEN);
    }
    else
        mistake("Not a bridge: the city stays connected without road " + to_string(e.u) + " - " + to_string(e.v) + ".");
}

void act5_level1::tryArticulation(int v)
{
    int parts = partsWithout(v, -1, true, comp);
    if (parts > baseParts)
    {
        answered = true;
        remA = v; remB = -1;
        partsAfter = parts;
        score++;
        if (articulationRef.empty() && refA != -1) articulationRef = to_string(refA);
        say("Correct! Without district " + to_string(v) + " the city falls into " + to_string(parts) + " parts.", GREEN);
    }
    else
        mistake("Not an articulation point: the rest stays connected without district " + to_string(v) + ".");
}

void act5_level1::advance()
{
    if (score >= winScore) won = true;
    else newQuestion();
}

float act5_level1::distToRoad(Vector2f p, Vector2f a, Vector2f b) const
{
    Vector2f d = b - a;
    float len2 = d.x * d.x + d.y * d.y;
    float t = ((p.x - a.x) * d.x + (p.y - a.y) * d.y) / len2;
    if (t < 0.f) t = 0.f;
    if (t > 1.f) t = 1.f;
    Vector2f q = a + d * t;
    return sqrt((p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y));
}

int act5_level1::roadAt(Vector2f p) const
{
    if (city->getClickedNode(p, RADIUS) != -1) return -1;
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        if (distToRoad(p, city->position[e.u], city->position[e.v]) <= 12.f) return i;
    }
    return -1;
}

void act5_level1::handleInput()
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
            nextScreen = 13;
            continue;
        }
        if (!city) continue;
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::R) { onEnter(); continue; }

        if (won)
        {
            if ((e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) ||
                (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left))
                nextScreen = 13;
            continue;
        }
        if (failed) continue;

        if (answered)
        {
            if ((e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) ||
                (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left))
                advance();
            continue;
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));
            int node = city->getClickedNode(click, RADIUS);
            int road = roadAt(click);

            if (questionType == Q_BRIDGE)
            {
                if (road != -1) tryBridge(road);
                else if (node != -1) say("A bridge is a ROAD - click a road, not a district.", GOLD);
            }
            else
            {
                if (node != -1) tryArticulation(node);
                else if (road != -1) say("An articulation point is a DISTRICT - click a district.", GOLD);
            }
        }
    }
}

void act5_level1::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void act5_level1::drawButton(float x, float y, float w, float h, const string& label, Color outline)
{
    RectangleShape btn(Vector2f(w, h));
    btn.setPosition(x, y);
    btn.setFillColor(Color(26, 54, 64));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(outline);
    window.draw(btn);
    drawText(label, x + w / 2.f, y + h / 2.f, 25, LIGHT, true);
}

void act5_level1::drawRoads()
{
    Vector2f mouse = window.mapPixelToCoords(Mouse::getPosition(window));
    int hover = (!answered && questionType == Q_BRIDGE) ? roadAt(mouse) : -1;

    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        Color c = GREY;
        float th = 4.f;
        bool removed = answered && ((remB == -1) ? (e.u == remA || e.v == remA)
            : ((e.u == remA && e.v == remB) || (e.u == remB && e.v == remA)));

        if (i == hover) { c = GOLD; th = 8.f; }
        if (removed) { c = RED; th = 5.f; }
        drawGraphEdge(window, city->position[e.u], city->position[e.v], th, c);

        if (removed && remB != -1)      
        {
            Vector2f mid = (city->position[e.u] + city->position[e.v]) / 2.f;
            CircleShape badge(15.f);
            badge.setOrigin(15.f, 15.f);
            badge.setPosition(mid);
            badge.setFillColor(Color(8, 16, 22));
            badge.setOutlineThickness(3.f);
            badge.setOutlineColor(RED);
            window.draw(badge);
            drawText("X", mid.x, mid.y, 22, RED, true);
        }
    }
}

void act5_level1::drawNodes()
{
    for (int i = 0; i < V; i++)
    {
        Vector2f p = city->position[i];
        Color fill(14, 28, 34), outline = BLUE, text = LIGHT;
        float th = 3.f;
        string tag;

        if (answered)
        {
            if (remB == -1 && i == remA) { fill = Color(90, 30, 30); outline = RED; th = 6.f; tag = "removed"; }
            else
            {
                int k = comp[i] % 3;
                if (k == 0) { fill = Color(35, 95, 80);  outline = GREEN; }
                if (k == 1) { fill = Color(90, 60, 130); outline = Color(190, 150, 255); }
                if (k == 2) { fill = Color(120, 70, 30); outline = Color(255, 160, 80); }
                th = 5.f;
                tag = string("part ") + (char)('A' + comp[i]);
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
        if (!tag.empty()) drawText(tag, p.x, p.y + RADIUS + 16.f, 18, LIGHT, true);
    }
}

void act5_level1::drawSidePanel()
{
    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28, 190));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);

    drawText(questionType == Q_BRIDGE ? "BRIDGE" : "ARTICULATION POINT", 970, 148, 26, GOLD, true);
    if (questionType == Q_BRIDGE)
    {
        drawText("A bridge is a road whose removal", 740, 180, 23, LIGHT);
        drawText("splits the city into more parts.", 740, 207, 23, LIGHT);
    }
    else
    {
        drawText("An articulation point is a district whose", 740, 180, 23, LIGHT);
        drawText("removal (with its roads) splits the city.", 740, 207, 23, LIGHT);
    }

    drawText("Connected parts now:  " + to_string(baseParts), 740, 255, 25, GREEN);
    if (answered)
    {
        drawText("After the removal:  " + to_string(partsAfter) + " parts", 740, 290, 25, RED);
        for (int c = 0; c < partsAfter; c++)
        {
            string row = string(1, 'A' + c) + " = { ";
            int shown = 0;
            for (int i = 0; i < V; i++)
                if (comp[i] == c && !(remB == -1 && i == remA)) { row += to_string(i) + " "; shown++; }
            if (shown == 0) continue;
            drawText(row + "}", 740, 328.f + c * 32.f, 24, LIGHT);
        }
        drawText("Click or press ENTER to continue", 740, 455, 23, GOLD);
    }
    else
    {
        drawText("Degree of each district:", 740, 295, 23, GREEN);
        for (int i = 0; i < V; i++)
            drawText(to_string(i) + ":" + to_string(city->list.getDegree(i)), 740.f + i * 62.f, 328, 24, LIGHT);
        drawText(questionType == Q_BRIDGE ? "Hover a road to highlight it." : "Click the district you would block.", 740, 455, 22, GOLD);
    }
}

void act5_level1::drawBottomPanel()
{
    RectangleShape box(Vector2f(1170, 155));
    box.setPosition(60, 535);
    box.setFillColor(Color(12, 22, 28, 210));
    box.setOutlineThickness(2);
    box.setOutlineColor(GOLD);
    window.draw(box);

    string q = "Question " + to_string(score + (answered ? 0 : 1)) + " / " + to_string(winScore) + ":  ";
    if (questionType == Q_BRIDGE)
        q += "Click the BRIDGE - the road that disconnects the city if it is closed.";
    else
        q += "Click the ARTICULATION POINT - the district that disconnects the city.";
    drawText(q, 80, 548, 27, LIGHT);
    drawText(feedback, 80, 600, 24, feedbackColor);
    if (answered) drawButton(1020, 605, 180, 50, "CONTINUE", GOLD);
}

void act5_level1::drawResult()
{
    if (!won && !failed) return;

    RectangleShape dim(Vector2f(1280, 720));
    dim.setFillColor(Color(0, 0, 0, 220));
    window.draw(dim);

    if (failed)
    {
        drawText("ALARM TRIGGERED  (0 Stars)", 640, 280, 56, RED, true);
        drawText("Press R to Restart or ESC for Map", 640, 380, 28, GREEN, true);
        return;
    }

    int stars = mistakes == 0 ? 3 : (mistakes == 1 ? 2 : 1);
    drawText("LEVEL 5.1 COMPLETE!", 640, 210, 60, GOLD, true);
    drawText("Stars: " + to_string(stars) + " / 3     Mistakes: " + to_string(mistakes), 640, 295, 32, LIGHT, true);
    drawText("Bridge found: road " + bridgeRef + "       Articulation point found: district " + articulationRef, 640, 360, 28, GREEN, true);
    drawText("A road u-v is a bridge if low[v] > dt[u];  a district u is a cut vertex if low[v] >= dt[u].", 640, 425, 23, LIGHT, true);
    drawText("Click or press ENTER for the map.  R to replay.", 640, 495, 26, GREEN, true);
}

void act5_level1::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBackground)
    {
        window.draw(background);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 180));
        window.draw(tint);
    }
    drawText("LEVEL 5.1  -  FIND THE WEAK POINT", 60, 25, 40, LIGHT);

    if (!city)
    {
        drawText("Could not load assets/levels/level5.json (see console). ESC: Map", 60, 120, 28, RED);
        return;
    }

    drawText("Score: " + to_string(score) + "/" + to_string(winScore) + "     Heat: " + to_string(mistakes) + "/" +
        to_string(MISTAKE_LIMIT) + "     |     R: Restart     ESC: Map", 60, 78, 22, GREEN);

    drawRoads();
    drawNodes();
    drawSidePanel();
    drawBottomPanel();
    drawResult();
}