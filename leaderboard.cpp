#include "screenA.h"
#include <fstream>

LeaderboardScreen::LeaderboardScreen(RenderWindow& win) : Screen(win)
{
    font.loadFromFile("assets/fonts/BarlowCondensed-Regular.ttf");

    if (bgTex.loadFromFile("assets/pictures/mainMenu.jpeg"))
    {
        hasBg = true;
        bg.setTexture(bgTex);
        bg.setScale(1280.0f / bgTex.getSize().x, 720.0f / bgTex.getSize().y);
    }

    loadScores();
}

void LeaderboardScreen::onEnter()
{
    isActive = true;
    nextScreen = 14;
    loadScores();
}

void LeaderboardScreen::loadScores()
{
    entryCount = 0;
    ifstream in("assets/leaderboard.txt");
    if (!in.is_open()) return;

    string name;
    int stars, score;
    while (entryCount < MAX_ENTRIES && (in >> name >> stars >> score))
    {
        entries[entryCount].name = name;
        entries[entryCount].stars = stars;
        entries[entryCount].score = score;
        entryCount++;
    }
    in.close();
    sortScores();
}

void LeaderboardScreen::saveScores()
{
    ofstream out("assets/leaderboard.txt");
    if (!out.is_open()) return;

    for (int i = 0; i < entryCount; i++)
    {
        out << entries[i].name << " " << entries[i].stars << " " << entries[i].score << "\n";
    }
    out.close();
}

void LeaderboardScreen::sortScores()
{
    for (int i = 0; i < entryCount - 1; i++)
    {
        for (int j = 0; j < entryCount - i - 1; j++)
        {
            bool swapNeeded = false;
            if (entries[j].stars < entries[j + 1].stars)
                swapNeeded = true;
            else if (entries[j].stars == entries[j + 1].stars && entries[j].score < entries[j + 1].score)
                swapNeeded = true;

            if (swapNeeded)
            {
                LeaderboardEntry tmp = entries[j];
                entries[j] = entries[j + 1];
                entries[j + 1] = tmp;
            }
        }
    }
}

void LeaderboardScreen::recordRun(const string& playerName, int totalStars, int totalScore)
{
    loadScores();

    string cleanName = playerName.empty() ? "AGENT" : playerName;
    for (size_t i = 0; i < cleanName.size(); i++)
        if (cleanName[i] == ' ') cleanName[i] = '_';

    if (entryCount < MAX_ENTRIES)
    {
        entries[entryCount].name = cleanName;
        entries[entryCount].stars = totalStars;
        entries[entryCount].score = totalScore;
        entryCount++;
        sortScores();
    }
    else
    {
        int last = entryCount - 1;
        if (totalStars > entries[last].stars ||
            (totalStars == entries[last].stars && totalScore > entries[last].score))
        {
            entries[last].name = cleanName;
            entries[last].stars = totalStars;
            entries[last].score = totalScore;
            sortScores();
        }
    }

    saveScores();
}

void LeaderboardScreen::handleInput()
{
    Event e;
    while (window.pollEvent(e))
    {
        if (e.type == Event::Closed) nextScreen = 99;

        if (e.type == Event::KeyPressed)
        {
            if (e.key.code == Keyboard::Escape || e.key.code == Keyboard::BackSpace || e.key.code == Keyboard::Enter)
                nextScreen = 1; // Return to Main Menu
        }

        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
        {
            Vector2f click = window.mapPixelToCoords(Vector2i(e.mouseButton.x, e.mouseButton.y));
            if (backBtn.contains(click))
                nextScreen = 1; // Return to Main Menu
        }
    }
}

void LeaderboardScreen::drawText(const string& s, float x, float y, int size, Color color, bool centered)
{
    Text t(s, font, size);
    t.setFillColor(color);
    if (centered)
    {
        FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    }
    t.setPosition(x, y);
    window.draw(t);
}

void LeaderboardScreen::draw()
{
    window.clear(Color(8, 16, 22));
    if (hasBg)
    {
        window.draw(bg);
        RectangleShape tint(Vector2f(1280, 720));
        tint.setFillColor(Color(8, 16, 22, 150));
        window.draw(tint);
    }

    const Color GOLD{ 240, 185, 70 };
    const Color GREEN{ 135, 250, 192 };
    const Color LIGHT{ 230, 240, 242 };
    const Color TEAL_BORDER{ 68, 123, 106 };

    drawText("HEIST LEADERBOARD", 640, 62, 54, GOLD, true);
    drawText("TOP OPERATIVES BY STARS & SCORE", 640, 112, 24, GREEN, true);

    // Main table panel
    RectangleShape panel(Vector2f(840, 445));
    panel.setPosition(220, 150);
    panel.setFillColor(Color(12, 22, 28, 185));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(GOLD);
    window.draw(panel);

    drawText("RANK", 310, 182, 26, GOLD, true);
    drawText("OPERATIVE", 520, 182, 26, GOLD, true);
    drawText("STARS", 770, 182, 26, GOLD, true);
    drawText("SCORE", 940, 182, 26, GOLD, true);

    RectangleShape divider(Vector2f(780, 2));
    divider.setPosition(250, 208);
    divider.setFillColor(TEAL_BORDER);
    window.draw(divider);

    if (entryCount == 0)
    {
        drawText("No completed runs recorded yet.", 640, 360, 28, LIGHT, true);
    }
    else
    {
        for (int i = 0; i < entryCount; i++)
        {
            float y = 238.f + i * 44.f;
            Color rowColor = (i == 0) ? GOLD : ((i == 1) ? GREEN : LIGHT);

            drawText("#" + to_string(i + 1), 310, y, 25, rowColor, true);
            drawText(entries[i].name, 520, y, 25, rowColor, true);
            drawText(to_string(entries[i].stars) + " / 30", 770, y, 25, rowColor, true);
            drawText(to_string(entries[i].score), 940, y, 25, rowColor, true);
        }
    }

    Vector2f m = window.mapPixelToCoords(Mouse::getPosition(window));
    bool hover = backBtn.contains(m);

    RectangleShape btn(Vector2f(backBtn.width, backBtn.height));
    btn.setPosition(backBtn.left, backBtn.top);
    btn.setFillColor(hover ? Color(26, 54, 64) : Color(20, 40, 50));
    btn.setOutlineThickness(2);
    btn.setOutlineColor(GOLD);
    window.draw(btn);

    drawText("BACK TO MENU", backBtn.left + backBtn.width / 2.f, backBtn.top + backBtn.height / 2.f, 25, LIGHT, true);
}