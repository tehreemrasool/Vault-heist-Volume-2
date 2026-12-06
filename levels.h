#pragma once
#include "screenA.h"
#include "cityGraph.h"
#include <ctime>
#include <climits>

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
    void onResume() override { isActive = true; nextScreen = 4; }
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

    static const int Q_BFS = 0;
    static const int Q_DFS = 1;
    static const int Q_COMP = 2;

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
    void onResume() override { isActive = true; nextScreen = 5; }
};

//--------------------Act2 level 1-----------------------------
class DijkstraSteps
{
public:
    static const int MAXV = 9;

private:
    Graph* g = nullptr;
    int n = 0;
    int dist[MAXV];
    int parent[MAXV];
    bool settled[MAXV];

public:
    void start(Graph& graph, int source)
    {
        g = &graph;
        n = graph.getVertices();
        for (int i = 0; i < n; i++) { dist[i] = INT_MAX; parent[i] = -1; settled[i] = false; }
        dist[source] = 0;
    }

    int distance(int v) const { return dist[v]; }
    int parentOf(int v) const { return parent[v]; }
    bool isSettled(int v) const { return settled[v]; }

    int minUnsettled() const
    {
        int best = INT_MAX;
        for (int i = 0; i < n; i++)
            if (!settled[i] && dist[i] < best) best = dist[i];
        return best;
    }

    bool finished() const { return minUnsettled() == INT_MAX; }
    bool canSettle(int u) const { return !settled[u] && dist[u] != INT_MAX && dist[u] == minUnsettled(); }
    void settle(int u) { settled[u] = true; }
    bool needsRelax(int u, int v) const { return !settled[v] && g->hasEdge(u, v); }

    int relaxedValue(int u, int v) const
    {
        int through = dist[u] + g->getCost(u, v);
        return through < dist[v] ? through : dist[v];
    }

    void relax(int u, int v)
    {
        int value = relaxedValue(u, v);
        if (value < dist[v]) { dist[v] = value; parent[v] = u; }
    }
    int buildPath(int target, int path[]) const
    {
        if (dist[target] == INT_MAX) return 0;
        int len = 0;
        for (int v = target; v != -1 && len < MAXV; v = parent[v]) path[len++] = v;
        for (int i = 0; i < len / 2; i++)
        {
            int t = path[i]; path[i] = path[len - 1 - i]; path[len - 1 - i] = t;
        }
        return len;
    }
};

class act2_level1 : public Screen
{
    static const int MAXV = DijkstraSteps::MAXV;
    static const int MISTAKE_LIMIT = 5;
    const float RADIUS = 28.f;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color BLUE{ 70, 140, 220 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };

    static const int P_PICK = 0;      
    static const int P_UPDATE = 1;    
    static const int P_PATH = 2;      

    CityGraph* city;
    DijkstraSteps steps;

    Texture backgroundTexture;
    Sprite background;
    bool hasBackground = false;
    Font font;
    int nextScreen;

    int mapIndex = 0;
    int source = 0, target = 0;
    int phase = P_PICK;
    int current = -1;
    int editing = -1;
    bool pending[MAXV];
    string input;

    int path[MAXV];
    int pathLen = 0;
    int routeHeat = 0;
    int optimalCost = 0;
    int heatCapacity = 0;
    int mistakes = 0;
    int stars = 0;
    bool assisted = false;
    bool won = false;
    bool failed = false;
    string failReason;

    string feedback;
    Color feedbackColor;

    string distText(int d) const;
    void loadMap();
    void restart();
    void say(const string& msg, Color c);
    void mistake(const string& msg);
    void pickVertex(int u);
    void applyUpdate();
    void advanceNeighbour();
    void startPathPhase();
    void addToPath(int v);
    void undoPath();
    void finishRoute();
    void doStep();
    void doRun();

    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawButton(float x, float y, float w, float h, const string& label, Color outline);
    void drawEdges();
    void drawNodes();
    void drawTable();
    void drawQuestionPanel();
    void drawResult();

public:
    act2_level1(RenderWindow& win);
    ~act2_level1();
    void draw() override;
    void handleInput() override;
    void update(float) override {}
    int getNextScreen() const override { return nextScreen; }
    void onResume() override { isActive = true; nextScreen = 6; }
    void onEnter() override;
};

///-----------------act 2 level 2
class BellmanSteps
{
public:
    static const int MAXV = 9;

private:
    Graph* g = nullptr;
    const EdgeList* roads = nullptr;
    int n = 0;
    int dist[MAXV];
    int parent[MAXV];
    int pass = 1;       
    int index = 0;      
    int last = -1;      
    int lastPass = 1;
    int offered = 0;    
    int before = 0;    
    bool changed = false;
    bool done = false;

public:
    void start(Graph& graph, const EdgeList& list, int source)
    {
        g = &graph;
        roads = &list;
        n = graph.getVertices();
        for (int i = 0; i < n; i++) { dist[i] = INT_MAX; parent[i] = -1; }
        dist[source] = 0;
        pass = 1; index = 0; last = -1; lastPass = 1;
        offered = before = INT_MAX;
        changed = false;
        done = roads->size() == 0;
    }

    int distance(int v) const { return dist[v]; }
    int parentOf(int v) const { return parent[v]; }
    int passNumber() const { return lastPass; }
    int totalPasses() const { return n - 1; }
    bool checking() const { return lastPass == n; }
    int lastRoad() const { return last; }
    int offeredValue() const { return offered; }
    int oldValue() const { return before; }
    bool lastImproved() const { return changed; }
    bool finished() const { return done; }
    void step()
    {
        if (done) return;
        Edge e = roads->get(index);
        last = index;
        lastPass = pass;
        before = dist[e.v];
        offered = dist[e.u] == INT_MAX ? INT_MAX : dist[e.u] + g->getCost(e.u, e.v);
        changed = offered < dist[e.v];

        if (changed && pass < n) { dist[e.v] = offered; parent[e.v] = e.u; }

        index++;
        if (index >= roads->size())
        {
            index = 0;
            if (pass == n) done = true;
            else pass++;
        }
    }
    int findCycle(int cycle[]) const
    {
        for (int i = 0; i < roads->size(); i++)
        {
            Edge e = roads->get(i);
            if (dist[e.u] == INT_MAX || dist[e.u] + g->getCost(e.u, e.v) >= dist[e.v]) continue;

            int p[MAXV];
            for (int k = 0; k < n; k++) p[k] = parent[k];
            p[e.v] = e.u;

            int x = e.v;
            for (int k = 0; k < n && x != -1; k++) x = p[x];   
            if (x == -1) continue;

            int len = 0, y = x;
            do { cycle[len++] = y; y = p[y]; } while (y != x && y != -1 && len < n);
            if (y != x) continue;

            for (int k = 0; k < len / 2; k++)
            {
                int t = cycle[k]; cycle[k] = cycle[len - 1 - k]; cycle[len - 1 - k] = t;
            }
            return len;
        }
        return 0;
    }
};

//----------------------------act 2, level 2 -----------------------
class act2_level2 : public Screen
{
    static const int MAXV = BellmanSteps::MAXV;
    static const int MAXE = 12;
    static const int MISTAKE_LIMIT = 3;
    static const int P_RELAX = 0;     
    static const int P_ASK = 1;       
    static const int P_CYCLE = 2;     
    const float RADIUS = 28.f;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };

    CityGraph* city;
    BellmanSteps steps;

    Texture backgroundTexture;
    Sprite background;
    bool hasBackground = false;
    Font font;
    int nextScreen;

    int mapIndex = 0;
    int source = 0;
    int phase = P_RELAX;
    float timer = 0.f;
    bool playing = true;
    bool hasCycle = false;      
    int picked[MAXV];
    int pickedLen = 0;
    int mistakes = 0;
    bool won = false;
    bool failed = false;

    string feedback;
    Color feedbackColor;

    void loadMap();
    void restart();
    void say(const string& msg, Color c);
    void mistake(const string& msg);
    void relaxOne();
    void relaxPass();
    void relaxAll();
    void answer(bool saidYes);
    void clickNode(int v);
    void submitCycle();
    int cycleCost(const int nodes[], int len) const;
    string valueText(int d) const;
    string cycleText(const int nodes[], int len) const;
    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawButton(float x, float y, float w, float h, const string& label, Color outline);
    void drawRoads();
    void drawNodes();
    void drawSidePanel();
    void drawBottomPanel();
    void drawResult();
    void onResume() override { isActive = true; nextScreen = 7; }


public:
    act2_level2(RenderWindow& win);
    ~act2_level2();
    void draw() override;
    void handleInput() override;
    void update(float time) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};


//------------act 5 level1 
class act5_level1 : public Screen
{
    static const int V = 7;
    static const int MISTAKE_LIMIT = 3;
    static const int Q_BRIDGE = 0;
    static const int Q_ARTICULATION = 1;
    const float RADIUS = 28.f;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color BLUE{ 70, 140, 220 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };

    CityGraph* city;
    Texture backgroundTexture;
    Sprite background;
    bool hasBackground = false;
    Font font;
    int nextScreen;

    int questionType = Q_BRIDGE;
    int questionCount = 0;
    int totalQuestions = 0;
    int startNode = 0;
    int winScore = 2;
    int score = 0;
    int mistakes = 0;
    bool answered = false;
    bool won = false;
    bool failed = false;

    int baseParts = 1;        
    int refA = -1, refB = -1;  
    int remA = -1, remB = -1;  
    int comp[V];               
    int partsAfter = 0;
    string bridgeRef, articulationRef;

    string feedback;
    Color feedbackColor;

    void newQuestion();
    void say(const string& msg, Color c);
    void mistake(const string& msg);
    int partsWithout(int a, int b, bool wholeDistrict, int outComp[]);
    void tryBridge(int edgeIndex);
    void tryArticulation(int v);
    void advance();
    int roadAt(Vector2f p) const;
    float distToRoad(Vector2f p, Vector2f a, Vector2f b) const;

    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawButton(float x, float y, float w, float h, const string& label, Color outline);
    void drawRoads();
    void drawNodes();
    void drawSidePanel();
    void drawBottomPanel();
    void drawResult();
public:
    act5_level1(RenderWindow& win);
    ~act5_level1();
    void draw() override;
    void handleInput() override;
    void update(float) override {}
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
    void onResume() override { isActive = true; nextScreen = 12; }

};

//-----------act5level 2

class act5_level2 : public Screen
{
    static const int MAXV = 7;
    static const int MAXE = 14;
    static const int MISTAKE_LIMIT = 4;
    static const int P_PATH = 0;     
    static const int P_AMOUNT = 1;   
    static const int P_CUT = 2;      
    const float RADIUS = 28.f;

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color GREY{ 90, 100, 108 };
    const Color BLUE{ 70, 140, 220 };
    const Color LIGHT{ 230, 240, 242 };
    const Color RED{ 255, 110, 110 };

    FlowNetwork* net;
    int V = 0;
    int roadCount = 0;
    int roadU[MAXE], roadV[MAXE];
    Vector2f position[MAXV];

    Texture backgroundTexture;
    Sprite background;
    bool hasBackground = false;
    Font font;
    int nextScreen;

    int mapIndex = 0;
    int source = 0, sink = 0;
    int maxFlow = 0;           
    int phase = P_PATH;
    int path[MAXV];
    int pathLen = 0;
    int bottle = 0;            
    string input;
    bool picked[MAXV];         
    int roundNumber = 0;
    int mistakes = 0;
    bool assisted = false;
    bool won = false;
    bool failed = false;

    string feedback;
    Color feedbackColor;

    void loadMap();
    void restart();
    void say(const string& msg, Color c);
    void mistake(const string& msg);
    void startPath();
    void clickNode(int v);
    void finishPath();
    void submitAmount();
    void submitCut();
    void doStep();
    void doRun();
    string pathText() const;

    void drawText(const string& s, float x, float y, int size, Color color, bool centered = false);
    void drawButton(float x, float y, float w, float h, const string& label, Color outline);
    void drawRoads();
    void drawNodes();
    void drawSidePanel();
    void drawBottomPanel();
    void drawResult();

public:
    act5_level2(RenderWindow& win);
    ~act5_level2();
    void draw() override;
    void handleInput() override;
    void update(float) override {}
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
    void onResume() override { isActive = true; nextScreen = 13; }

};