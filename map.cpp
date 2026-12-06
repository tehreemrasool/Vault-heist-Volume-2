#include <iostream>
#include <cmath>
using namespace std;
#include "screenA.h"
#include "helpers.h"

Map::Map(RenderWindow& window) : Screen(window), nextScreen(2), resumeScreen(4)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    backgroundTexture.loadFromFile("assets/pictures/map.jfif");
    background.setTexture(backgroundTexture);
    background.setScale(1280.0f / backgroundTexture.getSize().x, 720.0f / backgroundTexture.getSize().y);

    const int ids[TOTAL_LEVELS] = { 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };
    const string codes[TOTAL_LEVELS] = {
        "1.1", "1.2", "2.1", "2.2", "3.1", "3.2", "4.1", "4.2", "5.1", "5.2"
    };
    const string titles[TOTAL_LEVELS] = {
        "ACT 1.1 - MAP THE CITY",
        "ACT 1.2 - SCOUT THE DISTRICTS",
        "ACT 2.1 - FASTEST ESCAPE",
        "ACT 2.2 - TOLL TRAP",
        "ACT 3.1 - ACT 3 LEVEL 1",
        "ACT 3.2 - ACT 3 LEVEL 2",
        "ACT 4.1 - ACT 4 LEVEL 1",
        "ACT 4.2 - ACT 4 LEVEL 2",
        "ACT 5.1 - FIND THE WEAK POINT",
        "ACT 5.2 - ESCAPE CAPACITY"
    };
    const Vector2f coords[TOTAL_LEVELS] = {
        { 170.f, 520.f }, { 290.f, 380.f }, 
        { 430.f, 470.f }, { 540.f, 290.f },   
        { 680.f, 410.f }, { 790.f, 230.f },   
        { 910.f, 380.f }, { 1010.f, 210.f },  
        { 1110.f, 350.f }, { 1170.f, 160.f }  
    };

    for (int i = 0; i < TOTAL_LEVELS; i++)
    {
        nodes[i].screenId = ids[i];
        nodes[i].code = codes[i];
        nodes[i].title = titles[i];
        nodes[i].pos = coords[i];

        nodes[i].diamond.setSize(Vector2f(28.f, 28.f));
        nodes[i].diamond.setOrigin(14.f, 14.f);
        nodes[i].diamond.setPosition(coords[i]);
        nodes[i].diamond.setRotation(45.f);
        nodes[i].diamond.setFillColor(Color(14, 28, 34, 235));
        nodes[i].diamond.setOutlineThickness(2.5f);
        nodes[i].diamond.setOutlineColor(Color(68, 123, 106));

        nodes[i].label.setFont(font);
        nodes[i].label.setString(codes[i]);
        nodes[i].label.setCharacterSize(19);
        nodes[i].label.setFillColor(Color(230, 240, 242));
        FloatRect lb = nodes[i].label.getLocalBounds();
        nodes[i].label.setOrigin(lb.left + lb.width / 2.f, lb.top + lb.height / 2.f);
        nodes[i].label.setPosition(coords[i].x, coords[i].y + 32.f);
    }

    hoverTitle.setFont(font);
    hoverTitle.setCharacterSize(26);
    hoverTitle.setFillColor(Color(240, 185, 70));
    hoverTitle.setOutlineColor(Color(8, 16, 22));
    hoverTitle.setOutlineThickness(2.f);
    hoverTitle.setPosition(230.f, 655.f);

    menuBtn = makeRoundedRect(160, 44, 8);
    menuBtn.setPosition(40, 650);
    menuBtn.setFillColor(Color(14, 28, 34, 215));
    menuBtn.setOutlineThickness(2.0f);
    menuBtn.setOutlineColor(Color(68, 123, 106));

    menuBtnText.setFont(font);
    menuBtnText.setString("MAIN MENU");
    menuBtnText.setCharacterSize(22);
    menuBtnText.setLetterSpacing(1.2f);
    menuBtnText.setFillColor(Color(235, 245, 248));
    centerText(menuBtnText, menuBtn);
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
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));

            if (menuBtn.getGlobalBounds().contains(click))
            {
                nextScreen = 1;
                continue;
            }
            for (int i = 0; i < TOTAL_LEVELS; i++)
            {
                float dx = click.x - nodes[i].pos.x;
                float dy = click.y - nodes[i].pos.y;
                if (dx * dx + dy * dy <= 24.f * 24.f)
                {
                    nextScreen = nodes[i].screenId;
                    break;
                }
            }
        }
    }
}

void Map::update(float time)
{
    Vector2f mouse = window.mapPixelToCoords(Mouse::getPosition(window));
    applyHover(menuBtn, mouse, Color(68, 123, 106), Color(135, 250, 192));

    hoveredIndex = -1;
    for (int i = 0; i < TOTAL_LEVELS; i++)
    {
        float dx = mouse.x - nodes[i].pos.x;
        float dy = mouse.y - nodes[i].pos.y;
        bool isHovered = (dx * dx + dy * dy <= 24.f * 24.f);
        bool isCurrent = (nodes[i].screenId == resumeScreen);

        if (isHovered)
        {
            hoveredIndex = i;
            nodes[i].diamond.setScale(1.25f, 1.25f);
            nodes[i].diamond.setFillColor(Color(240, 185, 70));
            nodes[i].diamond.setOutlineColor(Color::White);
        }
        else if (isCurrent)
        {
            nodes[i].diamond.setScale(1.1f, 1.1f);
            nodes[i].diamond.setFillColor(Color(35, 110, 80));
            nodes[i].diamond.setOutlineColor(Color(135, 250, 192));
        }
        else
        {
            nodes[i].diamond.setScale(1.0f, 1.0f);
            nodes[i].diamond.setFillColor(Color(14, 28, 34, 235));
            nodes[i].diamond.setOutlineColor(Color(68, 123, 106));
        }
    }
}

void Map::draw()
{
    window.clear();
    window.draw(background);

    for (int i = 0; i + 1 < TOTAL_LEVELS; i++)
    {
        Vector2f a = nodes[i].pos;
        Vector2f b = nodes[i + 1].pos;
        Vector2f d = b - a;
        float len = sqrt(d.x * d.x + d.y * d.y);

        RectangleShape line(Vector2f(len, 3.f));
        line.setOrigin(0.f, 1.5f);
        line.setPosition(a);
        line.setRotation(atan2(d.y, d.x) * 180.f / 3.14159265f);
        line.setFillColor(Color(68, 123, 106, 180));
        window.draw(line);
    }
    for (int i = 0; i < TOTAL_LEVELS; i++)
    {
        window.draw(nodes[i].diamond);
        window.draw(nodes[i].label);
    }

    if (hoveredIndex != -1)
    {
        hoverTitle.setString(nodes[hoveredIndex].title);
        window.draw(hoverTitle);
    }

    window.draw(menuBtn);
    window.draw(menuBtnText);
}