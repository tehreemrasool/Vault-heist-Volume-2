#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "screenA.h"
#include "wgraph.h"
#include "level3.h"

using namespace sf;
using namespace std;

// Shared base for Level 3.1 (Kruskal) and Level 3.2 (Prim).
class MstScreen : public Screen
{
protected:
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

    // level data (loaded once)
    WGraph* g = nullptr;
    LevelInfo info;
    string loadError;
    KruskalRun refK;          // reference runs, used by Step and by the validator
    PrimRun refP;
    UnionFind* uf = nullptr;  // player's Union-Find (3.1)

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
    bool primMode = false;

    // player state
    int* edgeState = nullptr;    // 0 unused, 1 accepted (in MST), 2 rejected
    bool* processed = nullptr;   // edge has been decided (Kruskal)
    int* mstIds = nullptr;
    bool* inTree = nullptr;      // vertex is in the tree (Prim)
    int* scratch = nullptr;      // buffer for frontier edges
    int* rootOf = nullptr;       // Union-Find root of each vertex (for drawing)
    int* sizeOf = nullptr;
    int mstCount = 0;
    int mstTotal = 0;
    int selectedEdge = -1;       // gold edge (pending decision)
    int mistakes = 0;
    const int maxMistakes = 5;
    bool won = false;
    bool failed = false;
    bool demo = false;           // Step/Run used -> no stars
    bool running = false;
    float timer = 0.f;
    int starCount = 0;

    // texts
    string feedback;
    Color feedbackColor{ 135, 250, 192 };
    string failText;
    string hintText;
    string explainA, explainB;
    string res1, res2, res3, res4, res5;

    // setup / state
    bool setup(const string& jsonPath, const string& bgPath, int id, int nextId, const string& name);
    void resetCommon();
    void mistake(const string& msg);
    void correct(const string& msg);
    void finalize();
    void updateSets();

    // geometry
    int edgeAt(Vector2f p) const;

    // drawing
    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawButton(const FloatRect& r, const string& label, Color outline, bool enabled);
    void drawDashed(Vector2f a, Vector2f b, float thickness, Color color);
    void drawGraph();
    void drawQuestionPanel();

    // level-specific parts
    virtual void resetLevel() = 0;
    virtual void clickEdge(int e) = 0;
    virtual bool demoStep() = 0;                 // one Step; false = nothing left to do
    virtual void drawStatePanel() = 0;
    virtual void drawExtraControls() {}
    virtual bool clickExtra(Vector2f) { return false; }

public:
    MstScreen(RenderWindow& win) : Screen(win) {}
    virtual ~MstScreen();
    MstScreen(const MstScreen&) = delete;
    MstScreen& operator=(const MstScreen&) = delete;

    void draw() override;
    void handleInput() override;
    void update(float dt) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
    bool getResult(int& stars, int& score, int& alarm, int& penalties) const override;
};

// ---------------- Level 3.1 : Build the Tunnel (Kruskal + Union-Find), screen ID 8 ----------------
class LevelThreeOne : public MstScreen
{
    const FloatRect acceptBtn{ 880.f, 576.f, 150.f, 40.f };
    const FloatRect rejectBtn{ 1040.f, 576.f, 150.f, 40.f };

    bool applyDecision(int id, bool accept);
    string setsText();
protected:
    void resetLevel() override;
    void clickEdge(int e) override;
    bool demoStep() override;
    void drawStatePanel() override;
    void drawExtraControls() override;
    bool clickExtra(Vector2f p) override;
public:
    LevelThreeOne(RenderWindow& win);
};

// ---------------- Level 3.2 : Power the District (Prim), screen ID 9 ----------------
class LevelThreeTwo : public MstScreen
{
    void commitEdge(int id);
protected:
    void resetLevel() override;
    void clickEdge(int e) override;
    bool demoStep() override;
    void drawStatePanel() override;
public:
    LevelThreeTwo(RenderWindow& win);
};