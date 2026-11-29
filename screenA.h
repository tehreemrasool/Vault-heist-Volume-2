#pragma once
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <iostream>
#include <string>

using namespace sf;
using namespace std;

bool isMouseOver(RenderWindow& w, float x, float y, float width, float height);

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
    //void updateCyberHover(ConvexShape& btn, Vector2f mouse, Color normalOutline, Color hoverOutline);

public:
    MainMenuScreen(RenderWindow& win);
    void draw() override;
    void handleInput() override;
    void update(float time) override;
    int getNextScreen() const override { return nextScreen; }
    void onEnter() override;
};