#pragma once
#include "screenA.h"
#include "cityGraph.h"
#include <ctime>

class LevelOne : public Screen
{
    static const int V = 6;
    static const int E = 8;
    static const int WIN_SCORE = 5;
    int winScore = 5;
    bool won = false;
    bool failed = false;
    const float RADIUS = 28.f;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color LIGHT{ 230, 240, 242 };

    CityGraph* city;

    Texture backgroundTexture;
    Sprite background;
    bool hasBackground = false;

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
    int heat;
    int heatCapacity;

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


//----------------------------act 1, level 2-----------------------

class act1_level2 : public Screen
{
    static const int V = 7;
    static const int MAXE = 12;
    const float RADIUS = 28.f;
    int winScore = 3;           
    int totalQuestions = 0;
    bool won = false;
    bool failed = false;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };

    enum QType { Q_BFS = 0, Q_DFS = 1, Q_COMP = 2 };

    CityGraph* city;
    Texture backgroundTexture;
    Sprite background;
    bool hasBackground = false;

    Font font;
    int nextScreen;

    int questionType, questionCount, score, mistakes;
    int heat, heatCapacity;
    int startNode;

    int order[V], orderCount;     
    bool visited[V];
    bool picked[V];               
    int comp[V], compCount;       
    int solvedComp[V];            
    int compStep;                 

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
    act1_level2(RenderWindow& win);
    ~act1_level2();
    void draw() override;
    void handleInput() override;
    void update(float) override {}
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};