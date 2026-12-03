#include <iostream>
#include <cmath>
using namespace std;
#include "screenA.h"
#include "helpers.h"


Map::Map(RenderWindow& window) : Screen(window),nextScreen(2)
{
	font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

	backgroundTexture.loadFromFile("assets/pictures/map.jfif");
	background.setTexture(backgroundTexture);
	background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);
}

void Map::onEnter()
{
	isActive = true;
	nextScreen = 2;
}


void Map::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            nextScreen = 4;
        }
    }
}

void Map::update(float time) {}

void Map::draw()
{
    window.clear();
    window.draw(background);
}