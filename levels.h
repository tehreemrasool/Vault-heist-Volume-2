#pragma once
#include "screenA.h"
#include "cityGraph.h"
#include <ctime>

class LevelOne : public Screen
{
    static const int V = 6;
    static const int E = 8;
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