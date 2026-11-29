#include <iostream>
#include <cmath>
using namespace std;
#include "screenA.h"
#include "helpers.h"

void MainMenuScreen::styleButton(ConvexShape& btn, Text& txt, const string& label, float x, float y, Color outlineCol)
{
    btn = makeRoundedRect(200, 54, 8);
    btn.setPosition(x, y);
    btn.setFillColor(Color(14, 28, 34, 215));
    btn.setOutlineThickness(2.0f);
    btn.setOutlineColor(outlineCol);

    txt.setFont(font2);
    txt.setString(label);
    txt.setCharacterSize(24);
    txt.setLetterSpacing(1.3f);
    txt.setFillColor(Color(235, 245, 248));
    centerText(txt, btn);
}



// ------------------------------------- MainMenuScreen ----------------
MainMenuScreen::MainMenuScreen(RenderWindow& win) : Screen(win), nextScreen(1)
{
    font.loadFromFile("assets/fonts/BlackOpsOne.ttf");
    font2.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    backgroundTexture.loadFromFile("assets/pictures/menu2.jfif");
    background.setTexture(backgroundTexture);
    background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);

    darkTint.setSize(Vector2f(1280.0f, 720.0f));
    darkTint.setFillColor(Color(5, 10, 14, 75));

    title.setFont(font);
    title.setString("VAULT HEIST");
    title.setCharacterSize(86);
    title.setFillColor(Color(215, 222, 224));
    title.setOutlineColor(Color(10, 15, 18));
    title.setOutlineThickness(3);
    title.setPosition(60, 35);

    subtitle.setFont(font2);
    subtitle.setString("THE ESCAPE NETWORK");
    subtitle.setCharacterSize(28);
    subtitle.setLetterSpacing(2.5f);
    subtitle.setFillColor(Color(68, 123, 106));
    subtitle.setOutlineColor(Color::White);
    subtitle.setOutlineThickness(1);
    subtitle.setPosition(64, 132);

    Color goldOutline(240, 185, 70);
    Color normalOutline(68, 123, 106);

    styleButton(button, buttonText, "ENTER THE MAZE", 60, 315, goldOutline);
    styleButton(instructionButton, buttontext2, "INSTRUCTIONS", 60, 388, normalOutline);
    styleButton(leaderboardButton, leaderboardText, "LEADERBOARD", 60, 461, normalOutline);
    styleButton(extraButton, extraText, "SAND BOX", 60, 534, normalOutline);

    storyBox.setSize(Vector2f(500, 300));
    storyBox.setPosition(700, 350);
    storyBox.setFillColor(Color(12, 22, 28, 220));
    storyBox.setOutlineThickness(1.5f);
    storyBox.setOutlineColor(Color(68, 123, 106));

    storyLine.setFont(font2);
    storyLine.setString(
        "You managed to break into the vault,\n"
        "but your presence has been detected.\n"
        "The city is now your maze.\n"
        "Every road, every connection, every decision\n"
        "could lead you closer to freedom or trap you forever.\n"
        "You made it in.\n"
        "But can you make your way out?"
    );
    storyLine.setFillColor(Color(230, 240, 242));
    storyLine.setCharacterSize(25);
    storyLine.setLineSpacing(1.25f);
    storyLine.setPosition(storyBox.getPosition().x + 28, storyBox.getPosition().y + 24);

    
}

void MainMenuScreen::onEnter()
{
    isActive = true;
    nextScreen = 1;
    levelNumber = 0;
}

void MainMenuScreen::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::Resized)
        {
            window.setView(View(FloatRect(0, 0, 1280, 720)));
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));        //<-
            if (button.getGlobalBounds().contains(click))
                nextScreen = 2;
            else if (instructionButton.getGlobalBounds().contains(click))
                nextScreen = 3;
            else if (leaderboardButton.getGlobalBounds().contains(click))
                nextScreen = 26;
            else if (extraButton.getGlobalBounds().contains(click))
                nextScreen = 23;

            levelNumber = 1;
        }
    }
}

void MainMenuScreen::update(float time)
{
    Vector2f mouse = window.mapPixelToCoords(Mouse::getPosition(window));                 //-<
    applyHover(button, mouse,Color (68, 123, 106),Color (135, 250, 192));
    applyHover(instructionButton, mouse, Color(68, 123, 106), Color(135, 250, 192));
    applyHover(leaderboardButton, mouse, Color(68, 123, 106), Color(135, 250, 192));
    applyHover(extraButton, mouse, Color(68, 123, 106), Color(135, 250, 192));
}

void MainMenuScreen::draw()
{
    window.clear();
    window.draw(background);
    window.draw(darkTint);

    window.draw(storyBox);
    window.draw(storyLine);

    window.draw(title);
    window.draw(subtitle);

    window.draw(button);
    window.draw(buttonText);
    window.draw(instructionButton);
    window.draw(buttontext2);
    window.draw(leaderboardButton);
    window.draw(leaderboardText);
    window.draw(extraButton);
    window.draw(extraText);
}


