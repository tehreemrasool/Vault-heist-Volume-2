#pragma once
// Level 4 GUI: shared base SequenceScreen + 4.1 (Kahn, screen 10) + 4.2 (Bipartite, screen 11).
// Each level plays TWO maps in sequence. NO STL, NO enums, NO globals.
#include <SFML/Graphics.hpp>
#include <string>
#include "screenA.h"
#include "wgraph.h"
#include "level4.h"

using namespace sf;
using namespace std;

class SequenceScreen : public Screen
{
protected:
    static const int MAXV = 16;
    static const int MAPS = 2;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };
    const Color BLUE{ 70, 140, 220 };
    const Color TEAL_FILL{ 35, 95, 95 };
    const Color TEAL_LINE{ 110, 190, 190 };
    const float RADIUS = 28.f;

    const FloatRect stepBtn{ 760.f, 632.f, 140.f, 44.f };
    const FloatRect runBtn{ 920.f, 632.f, 140.f, 44.f };
    const FloatRect restartBtn{ 1080.f, 632.f, 140.f, 44.f };

    // level data
    WGraph* g = nullptr;
    LevelInfo info;
    string loadError;
    string path;
    int mapTotal = 0;
    int cur = 0;                 // which map (0 or 1)

    // drawing resources
    Font font;
    Texture bgTex;
    Sprite bg;
    bool hasBg = false;

    // screen switching
    int nextScreen = 0;
    int ownId = 0;
    int nextLevelId = 2;
    string levelName;

    // player state
    const int maxMistakes = 5;
    int mistakes = 0;
    bool won = false;
    bool failed = false;
    bool demo = false;
    bool running = false;
    bool waitNext = false;       // map solved, waiting for click/ENTER
    float timer = 0.f;
    int starCount = 0;

    // texts
    string feedback;
    Color feedbackColor{ 135, 250, 192 };
    string failText, hintText, explainA, explainB;
    string resLine[8];
    int resCount = 0;

    // setup / flow
    void setup(const string& jsonPath, const string& bgPath, int id, int nextId, const string& name);
    void restartAll();
    void loadMap(int k);
    void advanceMap();
    void mapDone();                          // current map validated and solved
    void failMap(const string& why);         // validation failed
    void mistake(const string& msg);
    void correct(const string& msg);
    void addResult(const string& s);
    bool stepOnce();
    int vertexAt(Vector2f p) const;
    Vector2f pos(int i) const { return Vector2f(g->x(i), g->y(i)); }

    // drawing helpers
    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawButton(const FloatRect& r, const string& label, Color outline, bool enabled);
    void drawSeg(Vector2f a, Vector2f b, float thickness, Color color);
    void drawDashed(Vector2f a, Vector2f b, float thickness, Color color);
    void drawArrowHead(Vector2f a, Vector2f b, Color color);
    void drawVertex(int i, Color fill, Color outline, float th, const string& tag);
    void drawQuestionPanel();

    // level-specific parts
    virtual void startMap() = 0;                 // g is loaded; reset per-map state
    virtual void clickVertex(int v) = 0;
    virtual bool demoStep() = 0;                 // one STEP; false = nothing left
    virtual void drawBoard() = 0;
    virtual void drawStatePanel() = 0;
    virtual void drawExtraControls() {}
    virtual bool clickExtra(Vector2f) { return false; }

public:
    SequenceScreen(RenderWindow& win) : Screen(win) {}
    virtual ~SequenceScreen();
    SequenceScreen(const SequenceScreen&) = delete;
    SequenceScreen& operator=(const SequenceScreen&) = delete;

    void draw() override;
    void handleInput() override;
    void update(float dt) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
    bool getResult(int& stars, int& score, int& alarm, int& penalties) const override;
};

// ---------------- Level 4.1 : Schedule the Heist (Kahn), screen ID 10 ----------------
class LevelFourOne : public SequenceScreen
{
    bool removed[MAXV];
    int indegLeft[MAXV];
    int order[MAXV];
    int orderNum[MAXV];
    int orderCount = 0;
    bool declaredImpossible = false;
    TopoRun ref;

    const FloatRect impossibleBtn{ 880.f, 576.f, 310.f, 40.f };

    int freeCount() const;
    void removeVertex(int v);
    void declareImpossible();
    void finishDag();
protected:
    void startMap() override;
    void clickVertex(int v) override;
    bool demoStep() override;
    void drawBoard() override;
    void drawStatePanel() override;
    void drawExtraControls() override;
    bool clickExtra(Vector2f p) override;
public:
    LevelFourOne(RenderWindow& win);
};

// ---------------- Level 4.2 : Crew Assignment (Bipartite BFS), screen ID 11 ----------------
class LevelFourTwo : public SequenceScreen
{
    int color[MAXV];             // -1 unassigned, 0 = Team A, 1 = Team B
    int selected = -1;
    int assigned = 0;
    bool conflictFound = false;
    int conflictVertex = -1;
    int demoPos = 0;
    BipartiteRun ref;

    const FloatRect teamABtn{ 760.f, 576.f, 140.f, 40.f };
    const FloatRect teamBBtn{ 910.f, 576.f, 140.f, 40.f };
    const FloatRect conflictBtn{ 1060.f, 576.f, 150.f, 40.f };

    bool pickable(int v) const;
    bool inProofEdge(int e) const;
    bool inProofVertex(int v) const;
    string teamList(int c) const;
    string neighbourList(int v, int c) const;
    void assignTeam(int c);
    void declareConflict();
    void finishBipartite();
    void finishConflict();
protected:
    void startMap() override;
    void clickVertex(int v) override;
    bool demoStep() override;
    void drawBoard() override;
    void drawStatePanel() override;
    void drawExtraControls() override;
    bool clickExtra(Vector2f p) override;
public:
    LevelFourTwo(RenderWindow& win);
};