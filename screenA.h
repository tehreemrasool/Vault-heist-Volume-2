#pragma once
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <iostream>
#include <string>

using namespace sf;
using namespace std;

inline bool isMouseOver(RenderWindow& w, float x, float y, float width, float height);

class Screen {
protected:
    RenderWindow& window;
    int levelNumber;
    bool isActive;

public:
    Screen(RenderWindow& win) : window(win), isActive(false), levelNumber(0) {}
    virtual ~Screen() = default;

    virtual void draw() = 0;
    virtual bool getResult(int& stars, int& score, int& alarm, int& penalties) const { return false; }
    virtual void handleInput() = 0;
    virtual void update(float time) = 0;
    virtual int getNextScreen() const = 0;
    virtual void onResume() { isActive = true; }
    virtual void onEnter() { isActive = true; }
    virtual void onExit() { isActive = false; }
};

// -----------------------------------MAIN MENU (SCREEN ID: 1)---------------------------------------
class MainMenuScreen : public Screen {
    Font font;
    Font font2;
    Text title;
    Text subtitle;
    Text storyLine;
    Text buttonText;
    Text buttontext2;
    Text leaderboardText;
    Text extraText;

    ConvexShape button;
    ConvexShape instructionButton;
    ConvexShape leaderboardButton;
    ConvexShape extraButton;

    RectangleShape storyBox;
    RectangleShape darkTint;

   

    Texture backgroundTexture;
    Sprite background;
    int nextScreen;

    void styleButton(ConvexShape& btn, Text& txt, const string& label, float x, float y, Color outlineCol);

public:
    MainMenuScreen(RenderWindow& win);
    void draw() override;
    void handleInput() override;
    void update(float time) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};


//-------------------------------MAP SCREEN (Screen ID 2)-------------------------------------- 

//-------------------------------MAP SCREEN (Screen ID 2)-------------------------------------- 
//-------------------------------MAP SCREEN (Screen ID 2)-------------------------------------- 

class Map : public Screen
{
    struct LevelNode {
        int screenId;
        string code;
        string title;
        Vector2f pos;
        RectangleShape diamond;
        Text label;
    };

    static const int TOTAL_LEVELS = 10;
    LevelNode nodes[TOTAL_LEVELS];

    Font font;
    ConvexShape menuBtn;
    Text menuBtnText;
    Text hoverTitle;
    int hoveredIndex = -1;
    int resumeScreen = 4;

    Texture backgroundTexture;
    Sprite background;
    int nextScreen;

public:
    Map(RenderWindow& win);
    void setResumeScreen(int id) { resumeScreen = (id >= 4) ? id : 4; }
    void draw() override;
    void handleInput() override;
    void update(float time) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};


//------------------------INSTRUCTION SCREEN (SCREENID #3)-------------------------------

class instructionWindow :public Screen
{
    Font font;
    Text instructions;
    Texture backgroundTexture;
    Sprite background;
    RectangleShape square;
    int nextScreen;
    int targetScreen;

public:
    instructionWindow(RenderWindow& window);
    void draw() override;
    void update(float time) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
    void handleInput() override;
};