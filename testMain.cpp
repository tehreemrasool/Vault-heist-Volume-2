//
//#include <iostream>
//#include <fstream>
//#include <string>
//#include <cstdlib>
//#include <climits>
//
//#include "level3.h"
//#include "level4.h"
//#include "cityGraph.h"
////#include "flowNetwork.h"
//#include "levels.h"
//
//using namespace std;
//
//class Tester
//{
//    static const int MAXLINES = 400;
//    int pass, fail;
//    int suitePass, suiteFail;
//    string failures[MAXLINES];
//    int failCount;
//    string report[MAXLINES];
//    int reportCount;
//
//    void addReport(const string& s)
//    {
//        if (reportCount < MAXLINES) report[reportCount++] = s;
//    }
//
//public:
//    Tester()
//    {
//        pass = fail = 0;
//        suitePass = suiteFail = 0;
//        failCount = 0;
//        reportCount = 0;
//    }
//
//    void record(bool ok, const char* expr, const char* file, int line)
//    {
//        if (ok) { pass++; suitePass++; return; }
//        fail++; suiteFail++;
//        if (failCount < MAXLINES)
//            failures[failCount++] = string("    FAIL ") + file + ":" + to_string(line) + "  " + expr;
//    }
//
//    void run(const string& name, void (*fn)(Tester&))
//    {
//        suitePass = suiteFail = 0;
//        int before = failCount;
//        fn(*this);
//        string head = string(suiteFail == 0 ? "[PASS] " : "[FAIL] ") + name +
//            "  (" + to_string(suitePass) + " passed, " + to_string(suiteFail) + " failed)";
//        addReport(head);
//        cout << head << "\n";
//        for (int i = before; i < failCount; i++)
//        {
//            addReport(failures[i]);
//            cout << failures[i] << "\n";
//        }
//    }
//
//    int failed() const { return fail; }
//
//    void finish()
//    {
//        cout << "\nTOTAL: " << pass << " passed, " << fail << " failed\n";
//        ofstream rep("test_report.txt");
//        rep << "Vault Heist - Unit Test Report\n==============================\n";
//        for (int i = 0; i < reportCount; i++) rep << report[i] << "\n";
//        rep << "\nTOTAL CHECKS: " << (pass + fail) << "\nPASSED: " << pass
//            << "\nFAILED: " << fail << "\nRESULT: "
//            << (fail == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << "\n";
//        rep.close();
//        cout << "Report written to test_report.txt\n";
//    }
//};
//
//#define CHECK(c) T.record((c), #c, __FILE__, __LINE__)
//#define CHECK_EQ(a, b) T.record(((long long)(a)) == ((long long)(b)), #a " == " #b, __FILE__, __LINE__)
//
//static void buildSampleMstGraph(WGraph& g)
//{
//    g.init(5, 7);
//    g.addEdge(0, 1, 2, false); 
//    g.addEdge(0, 3, 6, false); 
//    g.addEdge(1, 2, 3, false); // id 2
//    g.addEdge(1, 3, 8, false); // id 3
//    g.addEdge(1, 4, 5, false); // id 4
//    g.addEdge(2, 4, 1, false); // id 5
//    g.addEdge(3, 4, 4, false); // id 6
//}
//
//static void test_union_find(Tester& T)
//{
//    UnionFind uf(5);
//    CHECK_EQ(uf.components(), 5);
//    CHECK(!uf.connected(0, 1));
//    CHECK(uf.unite(0, 1));
//    CHECK(uf.connected(0, 1));
//    CHECK_EQ(uf.components(), 4);
//    CHECK(!uf.unite(0, 1));                 // already in same set
//    CHECK(uf.unite(1, 2));
//    CHECK(uf.connected(0, 2));
//    CHECK_EQ(uf.components(), 3);
//}
//
//static void test_kruskal_and_prim(Tester& T)
//{
//    WGraph g;
//    buildSampleMstGraph(g);
//
//    KruskalRun kr;
//    kr.run(g);
//    CHECK(kr.spanning());
//    CHECK_EQ(kr.mstEdgeCount(), 4);
//    CHECK_EQ(kr.totalWeight(), 10);
//    CHECK(Validator::kruskalStepsSorted(g, kr));
//
//    PrimRun pr;
//    CHECK(pr.run(g, 0));
//    CHECK(pr.spanning());
//    CHECK_EQ(pr.mstEdgeCount(), 4);
//    CHECK_EQ(pr.reachedCount(), 5);
//    CHECK_EQ(pr.totalWeight(), 10);
//    CHECK(Validator::kruskalMatchesPrim(kr, pr));
//    CHECK(!pr.run(g, 99));                 
//
//    int mstIds[4];
//    for (int i = 0; i < 4; i++) mstIds[i] = kr.mstEdge(i);
//    string why;
//    CHECK(Validator::validateSpanningTree(g, mstIds, 4, 10, why));
//    CHECK(!Validator::validateSpanningTree(g, mstIds, 4, 99, why)); 
//
//    WGraph disc;
//    disc.init(4, 2);
//    disc.addEdge(0, 1, 3, false);
//    disc.addEdge(2, 3, 4, false);
//    KruskalRun kDisc;
//    kDisc.run(disc);
//    CHECK(!kDisc.spanning());
//    CHECK_EQ(kDisc.mstEdgeCount(), 2);
//    CHECK_EQ(kDisc.totalWeight(), 7);
//    CHECK_EQ(Validator::componentCount(disc), 2);
//    CHECK(!Validator::isConnected(disc));
//}
//
//static void test_level3_player_validators(Tester& T)
//{
//    WGraph g;
//    buildSampleMstGraph(g);
//
//    bool processed[7] = { false };
//    CHECK(Validator::kruskalPickValid(g, processed, 5));  
//    CHECK(!Validator::kruskalPickValid(g, processed, 0)); 
//
//    UnionFind uf(5);
//    CHECK(Validator::kruskalDecisionCorrect(g, uf, 5, true));
//    CHECK(!Validator::kruskalDecisionCorrect(g, uf, 5, false));
//    uf.unite(2, 4);