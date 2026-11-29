#include <iostream>
#include <cmath>
using namespace std;
#include "screenA.h"
#include "helpers.h"


instructionWindow::instructionWindow(RenderWindow& window) : Screen(window), square(Vector2f(1280.0f, 720.0f))
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");
    instructions.setFont(font);
    instructions.setString("Press backspace to return to menu");



    if (backgroundTexture.loadFromFile("assets/pictures/menu2.jfif"))
    {
        background.setTexture(backgroundTexture);
        background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y
        );
    }
    instructions.setCharacterSize(22);
    instructions.setFillColor(Color::Black);

    FloatRect tb = instructions.getLocalBounds();
    instructions.setOrigin(tb.left + tb.width / 2.0f, tb.top + tb.height / 2.0f);
    instructions.setPosition(640, 360);

    const float pad = 40;
    square.setSize(Vector2f(tb.width + pad * 2, tb.height + pad * 2));
    square.setOrigin(square.getSize().x / 2.0f, square.getSize().y / 2.0f);
    square.setPosition(640, 360);
    square.setFillColor(Color(167, 186, 177, 140));
    square.setOutlineThickness(4);
    square.setOutlineColor(Color(68, 123, 106,194));
}

void instructionWindow::update(float time) {}


void instructionWindow::draw()
{
    window.draw(background);
    window.draw(square);
    window.draw(instructions);
}

void instructionWindow::onEnter()
{
    isActive = true;
    nextScreen = 3;

}

void instructionWindow::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;
        if (e.type == Event::KeyPressed)
        {
            if (e.key.code == Keyboard::BackSpace)
            {
                nextScreen = 1;
            }
        }

    }
}