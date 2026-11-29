#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include "helpers.h"
#include "screenA.h"
#include "gameLoop.h"
using namespace std;
using namespace sf;
#include <cmath>


int main()
{
    RenderWindow window(VideoMode(1280, 720), "Vault Heist: The Escape Network", Style::Default);

    gameLoop(window);
}