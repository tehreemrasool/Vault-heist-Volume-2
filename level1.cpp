#include "levels.h"
#include "levelLoader.h"
#include "helpers.h"

LevelOne::LevelOne(RenderWindow& win)
    : Screen(win), city(nullptr), nextScreen(4), currentRep(0), questionType(0),
    targetNode(0), score(0), questionCount(0), heat(0), heatCapacity(5)
{
    srand((unsigned)time(nullptr));
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    if (        backgroundTexture.loadFromFile("assets/pictures/act1level1.jfif"))
    {
        hasBackground = true;
        background.setTexture(backgroundTexture);
        background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);
    }

    resetGraph();
}

LevelOne::~LevelOne()
{
    delete city;
}

void LevelOne::resetGraph()
{
    delete city;
    city = loadCityGraph("assets/levels/level1_1.json", winScore);

    if (city && city->V != V)
    {
        cout << "level1.json must have exactly " << V << " vertices" << endl;
        delete city;
        city = nullptr;
    }
}

void LevelOne::onEnter()
{
    isActive = true;
    nextScreen = 4;
    score = 0;
    heat = 0;
    heatCapacity = 5;
    won = false;
    failed = false;
    questionCount = 0;
    currentRep = rand() % 3;
    feedback = "";
    resetGraph();
    nextQuestion();
}

void LevelOne::nextQuestion()
{
    questionType = questionCount % 3;
    if (questionType == 0)
        currentRep = rand() % 3;
    targetNode = rand() % V;
    degreeInput = "";
    for (int i = 0; i < V; i++) pickedNodes[i] = false;
    questionCount++;
}

void LevelOne::checkAnswer()
{
    bool correct = false;

    if (questionType == 1)
    {
        if (!degreeInput.empty())
            correct = checkDegree(city->list, targetNode, stoi(degreeInput));
    }
    else if (questionType == 2)
    {
        correct = true;
        for (int i = 0; i < V; i++)
        {
            if (pickedNodes[i] != city->list.hasEdge(targetNode, i))
            {
                correct = false;
                break;
            }
        }
    }

    if (correct)
    {
        score++;
        feedback = "Correct!";
        feedbackColor = GREEN;
        nextQuestion();
    }
    else
    {
        heat++;
        if (heat >= heatCapacity)
        {
            heat = heatCapacity;
            failed = true;
        }
        feedback = "Incorrect - check the graph/representation and try again. (+1 Heat)";
        feedbackColor = Color(255, 110, 110);
    }
}

void LevelOne::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::KeyPressed && e.key.code == Keyboard::N)
        {
            nextScreen = 5;
            continue;
        }

        if (failed)
        {
            if (e.type == Event::KeyPressed && e.key.code == Keyboard::R)
                onEnter();
            else if (e.type == Event::KeyPressed && e.key.code == Keyboard::Escape)
                nextScreen = 2;
            continue;
        }

        if (won)
        {
            if ((e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) ||
                (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left))
                nextScreen = 5;
            continue;
        }
        if (e.type == Event::KeyPressed)
        {
            if (e.key.code == Keyboard::BackSpace)
            {
                if (questionType == 1 && !degreeInput.empty())
                    degreeInput.pop_back();
                else if (questionType != 1)
                    nextScreen = 2;
            }
            if (e.key.code == Keyboard::Escape) nextScreen = 2;
            if (e.key.code == Keyboard::Enter && (questionType == 1 || questionType == 2))
                checkAnswer();
        }

        if (e.type == Event::TextEntered && questionType == 1)
        {
            if (e.text.unicode >= '0' && e.text.unicode <= '9' && degreeInput.size() < 2)
                degreeInput += static_cast<char>(e.text.unicode);
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

            if (questionType == 0)
            {
                for (int opt = 0; opt < 3; opt++)
                {
                    FloatRect btnRect(80.f + opt * 260.f, 610.f, 230.f, 48.f);
                    if (btnRect.contains(click))
                    {
                        if (opt == currentRep)
                        {
                            score++;
                            feedback = "Correct!";
                            feedbackColor = GREEN;
                            nextQuestion();
                        }
                        else
                        {
                            heat++;
                            if (heat >= heatCapacity)
                            {
                                heat = heatCapacity;
                                failed = true;
                            }
                            feedback = "Wrong representation - try again! (+1 Heat)";
                            feedbackColor = Color(255, 110, 110);
                        }
                    }
                }
            }
            else
            {
                FloatRect submitRect(1020.f, 605.f, 180.f, 50.f);
                if (submitRect.contains(click))
                    checkAnswer();
            }

            if (questionType == 2)
            {
                int clicked = city->getClickedNode(click, RADIUS);
                if (clicked != -1)
                    pickedNodes[clicked] = !pickedNodes[clicked];
            }
        }
        if (score >= WIN_SCORE) won = true;
    }
}

void LevelOne::drawText(const string& s, float x, float y, int size, Color color, bool centered)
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

void LevelOne::drawList()
{
    for (int i = 0; i < V; i++)
    {
        int nb[V];
        int c;
        city->list.getNeighbors(i, nb, c);

        string row = to_string(i) + "  :  ";
        for (int k = 0; k < c; k++) row += to_string(nb[k]) + "  ->  ";
        row += "NULL";
        drawText(row, 770, 195 + i * 48.f, 25, LIGHT);
    }
}

void LevelOne::drawMatrix()
{
    const float x0 = 830, y0 = 235, cell = 46;
    for (int i = 0; i < V; i++)
    {
        drawText(to_string(i), x0 + i * cell, y0 - 38, 24, GOLD, true);
        drawText(to_string(i), x0 - 45, y0 + i * cell, 24, GOLD, true);
        for (int j = 0; j < V; j++)
            drawText(city->matrix.hasEdge(i, j) ? "1" : "0", x0 + j * cell, y0 + i * cell, 24,
                city->matrix.hasEdge(i, j) ? LIGHT : GREY, true);
    }
}

void LevelOne::drawEdgeList()
{
    for (int i = 0; i < city->edgeList.size(); i++)
    {
        Edge e = city->edgeList.get(i);
        drawText("( " + to_string(e.u) + " , " + to_string(e.v) + " )", 860, 185 + i * 38.f, 24, LIGHT);
    }
}

void LevelOne::drawQuestionPanel()
{
    RectangleShape qBox(Vector2f(1170, 155));
    qBox.setPosition(60, 535);
    qBox.setFillColor(Color(12, 22, 28, 120));
    qBox.setOutlineThickness(2);
    qBox.setOutlineColor(GOLD);
    window.draw(qBox);

    if (!feedback.empty())
        drawText(feedback, 780, 550, 22, feedbackColor);

    if (questionType == 0)
    {
        drawText("Q: Which graph representation is currently shown on the right?", 80, 550, 28, LIGHT);
        const string options[3] = { "Adjacency List", "Adjacency Matrix", "Edge List" };
        for (int i = 0; i < 3; i++)
        {
            RectangleShape btn(Vector2f(230, 48));
            btn.setPosition(80.f + i * 260.f, 610.f);
            btn.setFillColor(Color(20, 40, 50));
            btn.setOutlineThickness(2);
            btn.setOutlineColor(Color(68, 123, 106));
            window.draw(btn);
            drawText(options[i], 80.f + i * 260.f + 115.f, 634.f, 24, LIGHT, true);
        }
    }
    else if (questionType == 1)
    {
        drawText("Q: What is the DEGREE of district " + to_string(targetNode) + "? (Type number & press Enter or Submit)",
            80, 550, 28, LIGHT);

        RectangleShape inputBox(Vector2f(140, 50));
        inputBox.setPosition(80, 605);
        inputBox.setFillColor(Color(8, 16, 22));
        inputBox.setOutlineThickness(2);
        inputBox.setOutlineColor(GREEN);
        window.draw(inputBox);

        drawText(degreeInput.empty() ? "_" : degreeInput, 150, 630, 28, GOLD, true);
    }
    else if (questionType == 2)
    {
        drawText("Q: Click all NEIGHBORS of district " + to_string(targetNode) + " on the graph, then click Submit.",
            80, 550, 28, LIGHT);
        drawText("Selected nodes are highlighted in GOLD.", 80, 615, 23, GREEN);
    }

    if (questionType == 1 || questionType == 2)
    {
        RectangleShape submitBtn(Vector2f(180, 50));
        submitBtn.setPosition(1020, 605);
        submitBtn.setFillColor(Color(26, 54, 64));
        submitBtn.setOutlineThickness(2);
        submitBtn.setOutlineColor(GOLD);
        window.draw(submitBtn);
        drawText("SUBMIT", 1110, 630, 25, LIGHT, true);
    }
}

void LevelOne::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBackground)
    {
        window.draw(background);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 165));
        window.draw(tint);
    }

    drawText("LEVEL 1.1  -  MAP THE CITY", 60, 25, 40, LIGHT);

    RectangleShape panel(Vector2f(520, 385));
    panel.setPosition(710, 125);
    panel.setFillColor(Color(12, 22, 28, 120));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(Color(68, 123, 106));
    window.draw(panel);

    drawText("DATA REPRESENTATION", 970, 148, 26, GOLD, true);

    drawCityGraph(
        window,
        *city,
        font,
        RADIUS,
        questionType != 0 ? targetNode : -1,
        questionType == 2 ? pickedNodes : nullptr
    );

    if (currentRep == 0) drawList();
    else if (currentRep == 1) drawMatrix();
    else drawEdgeList();

    drawQuestionPanel();
    drawText("Score: " + to_string(score) + "/" + to_string(WIN_SCORE) +
        "     Heat: " + to_string(heat) + "/" + to_string(heatCapacity) +
        "     |     ESC: Return to Map     |     N: Next level (test)", 60, 78, 22, GREEN);

    if (won)
    {
        RectangleShape dim(Vector2f(1280, 720));
        dim.setFillColor(Color(0, 0, 0, 200));
        window.draw(dim);
        drawText("LEVEL 1.1 COMPLETE!", 640, 290, 60, GOLD, true);
        drawText("Click or press ENTER to continue to Level 1.2", 640, 370, 28, GREEN, true);
    }
    else if (failed)
    {
        RectangleShape dim(Vector2f(1280, 720));
        dim.setFillColor(Color(0, 0, 0, 210));
        window.draw(dim);
        drawText("HEAT CAPACITY EXCEEDED!", 640, 280, 58, Color(255, 110, 110), true);
        drawText("Alarm triggered (0 Stars). Press R to Restart or ESC for Map.", 640, 360, 28, LIGHT, true);
    }
}