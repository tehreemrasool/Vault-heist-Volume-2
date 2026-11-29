#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
using namespace sf;
using namespace std;

static void applyHover(ConvexShape& btn, Vector2f mouse, Color normalOutline, Color hoverOutline)
{
    if (btn.getGlobalBounds().contains(mouse))
    {
        btn.setFillColor(Color(26, 54, 64, 240));
        btn.setOutlineColor(hoverOutline);
        btn.setOutlineThickness(3.0f);
    }
    else
    {
        btn.setFillColor(Color(14, 28, 34, 215));
        btn.setOutlineColor(normalOutline);
        btn.setOutlineThickness(2.0f);
    }
}
inline static void centerText(Text& t, const ConvexShape& b)
{
    FloatRect tb = t.getLocalBounds();
    FloatRect bb = b.getGlobalBounds();
    t.setOrigin(tb.left + tb.width / 2.0f, tb.top + tb.height / 2.0f);
    t.setPosition(bb.left + bb.width / 2.0f, bb.top + bb.height / 2.0f);
}

inline bool isMouseOver(RenderWindow& w, float x, float y, float width, float height)
{
    Vector2i mp = Mouse::getPosition(w);
    return mp.x >= x && mp.x <= x + width && mp.y >= y && mp.y <= y + height;
}
inline static ConvexShape makeRoundedRect(float w, float h, float r)
{
    const int pointsPerCorner = 8;
    const float PI = 3.14159265f;

    ConvexShape shape(pointsPerCorner * 4);

    float cx[4] = { r, w - r, w - r, r };
    float cy[4] = { r, r, h - r, h - r };
    float startAngle[4] = { 180, 270, 0, 90 };

    int index = 0;
    for (int c = 0; c < 4; c++)
    {
        for (int i = 0; i < pointsPerCorner; i++)
        {
            float angle = (startAngle[c] + 90.0f * i / (pointsPerCorner - 1)) * PI / 180.0f;
            shape.setPoint(index, Vector2f(cx[c] + r * cos(angle), cy[c] + r * sin(angle)));
            index++;
        }
    }
    return shape;
}

