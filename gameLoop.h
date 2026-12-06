#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include "helpers.h"
#include "screenA.h"
#include "levels.h"
#include "level3screens.h" 
#include "level4screens.h"
using namespace std;
using namespace sf;
#include <cmath>

inline void gameLoop(RenderWindow& window)
{
    window.setFramerateLimit(60);
    Music music;

    if (music.openFromFile("assets/themeSong.mp3"))
    {
        music.setLoop(true);
        music.play();
    }
    else
    {
        cout << "Music not loaded!" << endl;
    }


    MainMenuScreen menu(window);
    Map map(window);
    instructionWindow instructions(window);
    LevelOne level1(window);
    LevelThreeOne level3_1(window);
    LevelThreeTwo level3_2(window);
    LevelFourOne level4_1(window);
    LevelFourTwo level4_2(window);
    act1_level2 level2(window);
    Screen* current = &menu;   
    int currentId = 0;            
    act1_level2 act1_level2(window);
    act2_level1 act2_level1(window);
    act2_level2 act2_level2(window);
    act5_level1 act5_level1(window);
    act5_level2 act5_level2(window);


    Screen* current = &menu;
    int currentId = 1;
    int pausedId = 0;
    bool transitioning = false;
    bool switched = false;
    float transitionTime = 0;
    const float transitionDuration = 1.2f;
    int pendingScreen = currentId;

    current->onEnter();


    Clock clock;
    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        int next = current->getNextScreen();
        current->handleInput();
        if (next == 99)
        {
            window.close();
            break;
        }

        if (next == 99)
        {
            window.close();
            break;
        }

        if (!transitioning && next != currentId)
        {
            pendingScreen = next;
            transitioning = true;
            switched = false;
            transitionTime = 0;
        }
        if (transitioning)
        {
            transitionTime += dt;
            if (!switched && transitionTime >= transitionDuration / 2)
            {
                current->onExit();
                if (pendingScreen == 2 && currentId >= 4)
                {
                    pausedId = currentId;
                    map.setResumeScreen(pausedId);
                }

                if (pendingScreen == 1)
                {
                    current = &menu;
                    pausedId = 0;
                    map.setResumeScreen(4);
                }
                else if (pendingScreen == 2)
                    current = &map;
                else if (pendingScreen == 3)
                    current = &instructions;
                else if (pendingScreen == 4)
                    current = &level1;
                else if (pendingScreen == 5)
                    current = &level2;
                else if (pendingScreen == 8)
                    current = &level3_1;
                else if (pendingScreen == 9)
                    current = &level3_2;
                else if (pendingScreen == 10)
                    current = &level4_1;
                else if (pendingScreen == 11)
                    current = &level4_2;
                    current = &act1_level2;
                else if (pendingScreen == 6)
                    current = &act2_level1;
                else if (pendingScreen == 7)
                    current = &act2_level2;
                else if (pendingScreen == 12)
                    current = &act5_level1;
                else if (pendingScreen == 13)
                    current = &act5_level2;

                currentId = pendingScreen;

                if (currentId == pausedId)
                {
                    current->onResume();
                    pausedId = 0;
                }
                else if (currentId != 2)
                {
                    pausedId = 0;
                    current->onEnter();
                }
                else
                {
                    current->onEnter();
                }

                switched = true;
            }

            if (transitionTime >= transitionDuration)
            {
                transitioning = false;
            }
        }

        current->update(dt);

        current->draw();


        if (transitioning)
        {
            float alpha;

            if (transitionTime < transitionDuration / 2)
            {
                alpha = (transitionTime / (transitionDuration / 2)) * 255;
            }
            else
            {
                alpha = (1 - (transitionTime - transitionDuration / 2)
                    / (transitionDuration / 2)) * 255;
            }

            RectangleShape fade(Vector2f(1280, 720));
            fade.setPosition(0, 0);
            fade.setFillColor(Color(0, 0, 0, (int)alpha));

            window.draw(fade);
        }


        window.display();
    }

}