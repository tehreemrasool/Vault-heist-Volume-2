#pragma once
#include "screenA.h"
#include "cityGraph.h"
#include <ctime>

class LevelOne : public Screen
{
    static const int V = 6;
    static const int E = 8;
    static const int WIN_SCORE = 5;
    bool won = false;
    const float RADIUS = 28.f;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color LIGHT{ 230, 240, 242 };

    CityGraph* city;

    Font font;
    int nextScreen;

    int currentRep;
    int questionType;
    int targetNode;
    bool pickedNodes[V];
    string degreeInput;
    string feedback;
    Color feedbackColor;
    int score;
    int questionCount;

    void resetGraph();
    void nextQuestion();
    void checkAnswer();
    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawList();
    void drawMatrix();
    void drawEdgeList();
    void drawQuestionPanel();

public:
    LevelOne(RenderWindow& win);
    ~LevelOne();
    void draw() override;
    void handleInput() override;
    void update(float time) override {}
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};


//----------------------------level 2-----------------------

class LevelTwo : public Screen
{
    static const int V = 7;
    static const int MAXE = 12;
    const float RADIUS = 28.f;
    static const int WIN_SCORE = 4;
    bool won = false;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };

    enum QType { Q_BFS = 0, Q_DFS = 1, Q_COMP = 2, Q_CYCLE = 3 };

    CityGraph* city;
    Font font;
    int nextScreen;

    int questionType, questionCount, score, mistakes;
    int startNode;

    int order[V], orderCount;     // visit order for BFS/DFS
    bool visited[V];
    bool picked[V];               // components question: current selection
    int comp[V], compCount;       // correct labels from labelComponents
    int solvedComp[V];            // -1 or component id the player already got right
    int compStep;                 // 0 = A, 1 = B, 2 = C
    bool hasCycle;

    string feedback;
    Color feedbackColor;

    void newQuestion();
    void mistake(const string& msg);
    void correct(const string& msg);
    void submitComponent();
    void buildStates(int state[], string tags[]) const;

    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawSidePanel();
    void drawQuestionPanel();
    void drawButton(float x, float y, float w, float h, const string& label, Color outline);

public:
    LevelTwo(RenderWindow& win);
    ~LevelTwo();
    void draw() override;
    void handleInput() override;
    void update(float) override {}
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};