//Copyright (c) 2021 Toy Gun [doge]

#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdio.h>
#include <png.h>
#include <string>
#include <stdlib.h>
#include <vector>
#include <string.h>
#include <iostream>
#include <stdlib.h>
#include <time.h>
#include "framebuffer.h"
#include "graphics.h"
using namespace std;

#define print blitAlphaImageToScreen
PSP_MODULE_INFO("Chrome Dinosaur", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

// Jumping
const bool low = false;
const bool high = true;

// PSP Key constants
const int SQUARE = 1;
const int TRIANGLE = 2;
const int CIRCLE = 3;
const int CROSS = 4;
const int UP = 5;
const int DOWN = 6;
const int LEFT = 7;
const int RIGHT = 8;
const int START = 9;
const int SELECT = 10;
const int LTRIGGER = 11;
const int RTRIGGER = 12;
const int unit_num_x = 11;
const int unit_num_y = 13;
float game_speed = 7;

// Images of obstacles
Image *obstacle[15];

int exit_callback(void)
{
    sceKernelExitGame();
    return 0;
}
void CallbackThread(void *arg)
{
    int cbid;
    cbid = sceKernelCreateCallback("Exit Callback", (SceKernelCallbackFunction)exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
}
int SetupCallbacks(void)
{
    int thid = 0;
    thid = sceKernelCreateThread("update_thread", (SceKernelThreadEntry)CallbackThread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0)
    {
        sceKernelStartThread(thid, 0, 0);
    }
    return thid;
}

// Number controller
class NumCtler
{
private:
public:
    // Pictures of numbers
    static Image *number[10];

    // Load images
    void LoadNumbers();

    // Print numbers
    static void PrintNumber(int x, int y, int n);
};
// Image of numbers
Image *NumCtler::number[10];

// Dinosaur controller
class Dinosaur
{
private:
    // Dinosaur position
    // X positiong is always 50
    int dino_x = 50;
    static int dino_y;

    // Dinosaur config
    int dino_run = 0;
    int const_jump_force = 4;
    int jump_force = const_jump_force;
    int jump_limit = 7;
    float gravity = 0.28;
    int jump_time = 0;

    // Dinosaur image
    Image *dino_jump;
    Image *dino_dead;
    Image *dino_run1;
    Image *dino_run2;
    Image *dino_blink1;
    Image *dino_blink2;
    Image *dino_fast_run1;
    Image *dino_fast_run2;

    // Dinosaur state
    bool jumping = false;
    bool running = true;
    bool fastrunning = false;

    // Collision check
    static int coll[11][12];

public:
    // Collision check
    static bool Collide(int a1, int a2, int a3, int a4, int b1, int b2, int b3, int b4);
    static bool DinoCollider(int dy, int x, int y, int h, int w);
    static void GameCollider(int n, int x, int y);

    // Load images
    void DinoLoadImage();

    // Jumping action
    void StartJump(bool b);
    void DinoJump();
    void DinoFastRun(bool b);

    // Animation switch
    void DinoAnimation();

    // Get runtime to change dinosaur running animation
    void ReviseTime(int n);

    // Game over
    void DinoDead();
};
int Dinosaur::dino_y = 0;
int Dinosaur::coll[11][12] = {
    //1
    {6, 1, 5, 33, 1, 9, 3, 14, 13, 5, 3, 14},
    //2
    {6, 1, 5, 33, 1, 9, 3, 14, 13, 5, 3, 14},
    //3
    {6, 1, 5, 33, 1, 5, 4, 12, 13, 5, 3, 16},
    //4
    {6, 1, 5, 33, 1, 9, 3, 14, 13, 5, 3, 14},
    //5
    {6, 1, 5, 33, 1, 4, 3, 20, 13, 8, 3, 18},
    //6
    {6, 1, 5, 33, 1, 4, 3, 15, 13, 5, 3, 16},
    //7
    {9, 1, 7, 46, 1, 13, 5, 19, 19, 11, 5, 20},
    //8
    {9, 1, 7, 46, 1, 13, 5, 19, 19, 11, 4, 20},
    //9
    {9, 1, 7, 46, 1, 6, 5, 20, 19, 11, 5, 20},
    //10
    {9, 1, 7, 46, 1, 13, 5, 20, 19, 12, 4, 20},
    //11
    {17, 4, 4, 17, 7, 2, 35, 46, 45, 12, 5, 19},
};

// Obstacle controller
class Obstacle
{
private:
    // X position
    int ob_x = 480;

    // Define the type of obstacle randomly
    int type = rand() % 11;

    // Define the distance randomly
    int distance = rand() % 250 + 180;

    // Obstacle move speed
    int ob_speed;

public:
    // Define the type of obstacle randomly
    void RandType();

    // Calculate current location
    void CountX();

    // Conditions for destroy
    bool ObDestroy();

    // Judge teh distance to create a new obstacle
    bool JudgeDistance();

    // Print obstacle
    void ObPrint();

    // Get the type of obstacle
    int GetType();

    // Get X position
    int GetX();
};

//Create a Obstacle vectoer
vector<Obstacle> ob;

// Game Controller
class GameControl
{
private:
    // Score
    static int hi_score;
    static int score;

    // Type of Ground
    int ground_type = 0;
    int ground_type1 = 0;
    int ground_type2 = 0;
    int ground_type3 = 0;

    // Ground position
    int ground_x = 0;
    int ground_y = 215;

    // Game running time
    int time = 0;

    // Images
    Image *background;
    Image *ground[5];
    static Image *game_over;
    static Image *retry;
    Image *H;
    Image *I;
    Image *scoreback;

    // Get key information
    static SceCtrlData Key;

    //cloud
    Image *icloud[50];

public:
    void ReadKey();
    // Game over
    static void GameOver();

    // cloud
    void CreateCloud();
    void PrintCloud();
    void LoadCloud();

    void LoadObstacle();   // Load obstacle images
    void LoadBackGround(); // Load background images

    void PrintBackGround(); // Print background
    void ScreenPrint();     // Print PSP screen

    int GetTime(); // Return game running time
    int GetX();    // Return X position

    // Running the game
    void RunGame();

    // Key judgment
    static int KeyDetection();

    // Managing obstacles
    void PrintObstacle();  // Print obstacles
    void CreateObstacle(); // Create obstacles and destroy obstacles

    // Print score
    void PrintScore();
};
SceCtrlData GameControl::Key;
Image *GameControl::game_over;
Image *GameControl::retry;
int GameControl::hi_score = 0;
int GameControl::score = 0;

class Cloud
{
private:
public:
    int cloud_x = 0;
    int cloud_y = 0;
    int speed = 2;
};
vector<Cloud> cl;

Dinosaur dino;
GameControl game;
NumCtler num;
Cloud cld;

void NumCtler::LoadNumbers()
{
    char num[10][200];
    for (int i = 0; i < 10; i++)
    {
        sprintf(num[i], "numbers\\%d.png", i);
        NumCtler::number[i] = loadImage(num[i]);
    }
}
void NumCtler::PrintNumber(int x, int y, int n)
{
    bool flag = false;
    if (n < 0)
    {
        n = -n;
        flag = true;
    }
    int num_tmp = n;
    int num[1000];
    int num_i = 0;
    while (num_tmp >= 10)
    {
        num[num_i] = num_tmp % 10;
        num_tmp /= 10;
        num_i++;
    }
    num[num_i] = num_tmp;
    for (; num_i >= 0; num_i--)
    {
        print(0, 0, 9, 11, number[num[num_i]], x, y);
        x += unit_num_x;
    }
}

bool Dinosaur::Collide(int a1, int a2, int a3, int a4, int b1, int b2, int b3, int b4)
{
    a3 += a1;
    a4 += a2;
    b3 += b1;
    b4 += b2;
    //NumCtler::PrintNumber(a3, a4, 1);
    //NumCtler::PrintNumber(b3, b4, 0);

    if (b1 < a3 && b2 < a4 && a1 < b3 && a2 < b4)
        return true;
    return false;
}
bool Dinosaur::DinoCollider(int dy, int x, int y, int h, int w)
{
    if (Collide(50 + 22, dy + 2, 20, 15, x, y, h, w) ||
        Collide(50 + 2, dy + 17, 32, 8, x, y, h, w) ||
        Collide(50 + 12, dy + 33, 14, 12, x, y, h, w) ||
        Collide(50 + 2, dy + 25, 28, 8, x, y, h, w))
    {
        return true;
    }
    return false;
}
void Dinosaur::GameCollider(int n, int x, int y)
{
    int i = 0;
    while (i < 12)
    {
        if (DinoCollider(180 - dino_y, x + coll[n][i++], y + coll[n][i++], coll[n][i++], coll[n][i++]))
        {
            GameControl::GameOver();
        }
    }
}
void Dinosaur::DinoLoadImage()
{
    char dino_bf[100][200];
    sprintf(dino_bf[1], "dinosaur\\blink1.png");
    dino_jump = loadImage(dino_bf[1]);

    sprintf(dino_bf[2], "dinosaur\\run1.png");
    sprintf(dino_bf[3], "dinosaur\\run2.png");
    dino_run1 = loadImage(dino_bf[2]);
    dino_run2 = loadImage(dino_bf[3]);

    sprintf(dino_bf[4], "dinosaur\\dead.png");
    dino_dead = loadImage(dino_bf[4]);

    sprintf(dino_bf[5], "dinosaur\\blink1.png");
    sprintf(dino_bf[6], "dinosaur\\blink2.png");
    dino_blink1 = loadImage(dino_bf[5]);
    dino_blink2 = loadImage(dino_bf[6]);

    sprintf(dino_bf[7], "dinosaur\\fast_run1.png");
    sprintf(dino_bf[8], "dinosaur\\fast_run2.png");
    dino_fast_run1 = loadImage(dino_bf[7]);
    dino_fast_run2 = loadImage(dino_bf[8]);
}

void Dinosaur::DinoJump()
{
    if (jumping)
    {
        dino_y = (jump_force - gravity * jump_time) * jump_time;
        jump_time++;
    }
}
void Dinosaur::StartJump(bool b)
{
    if (b && jump_force <= jump_limit)
        jump_force++;
    if (jumping)
        return;
    dino_y = (jump_force - gravity * jump_time) * jump_time;
    jump_time++;
    dino_y++;
    jumping = true;
    running = false;
}
void Dinosaur::DinoAnimation()
{
    //NumCtler::PrintNumber(55, 160 - dino_y, dino_y);
    if (fastrunning && dino_y > 0)
    {
        jumping = false;

        dino_y -= 8;
    }

    if (dino_y <= 0)
    {
        jump_force = const_jump_force;
        dino_y = 0;
        jumping = false;
        running = true;
        jump_time = 0;
    }

    if (!running)
    {
        print(0, 0, 45, 47, dino_jump, 50, 180 - dino_y);
        return;
    }

    if (dino_run < 8)
    {
        if (fastrunning)
            print(0, 0, 59, 30, dino_fast_run1, 50, 180 - dino_y + 17);
        else
            print(0, 0, 45, 47, dino_run1, 50, 180 - dino_y);
    }
    else
    {
        if (fastrunning)
            print(0, 0, 59, 30, dino_fast_run2, 50, 180 - dino_y + 17);
        else
            print(0, 0, 45, 47, dino_run2, 50, 180 - dino_y);
    }
}

void Dinosaur::ReviseTime(int n)
{
    dino_run = n % 16;
}
void Dinosaur::DinoDead()
{
    print(0, 0, 44, 47, dino_dead, 51, 180 - dino_y);

    dino_y = 0;
    dino_run = 0;
    jumping = false;
    running = true;
    fastrunning = false;
}
void Dinosaur::DinoFastRun(bool b)
{
    fastrunning = b;
}

void Obstacle::RandType()
{
    type = rand() % 11;
}

void Obstacle::CountX()
{
    ob_x -= game_speed;
}
bool Obstacle::ObDestroy()
{
    return ob_x < -480;
}
bool Obstacle::JudgeDistance()
{
    return 480 - ob_x > distance;
}
void Obstacle::ObPrint()
{
    if (type < 6)
    {
        print(0, 0, 17, 35, obstacle[type], ob_x, 193);
        Dinosaur::GameCollider(type, ob_x, 193);
        //NumCtler::PrintNumber(ob_x, 180, ob_x);
    }
    else if (type < 10)
    {
        print(0, 0, 25, 50, obstacle[type], ob_x, 179);
        Dinosaur::GameCollider(type, ob_x, 179);
        //NumCtler::PrintNumber(ob_x, 160, ob_x);
    }
    else
    {
        print(0, 0, 51, 50, obstacle[type], ob_x, 178);
        Dinosaur::GameCollider(type, ob_x, 178);
        //NumCtler::PrintNumber(ob_x, 168, ob_x);
    }
}
int Obstacle::GetType()
{
    return type;
}

void GameControl::GameOver()
{
    int wait = 0;
    //NumCtler::PrintNumber(0, 4 * unit_num_y, 1);
    dino.DinoDead();
    print(0, 0, 191, 11, game_over, (480 - 191) / 2, (272 - 11) / 2 - 50);
    print(0, 0, 36, 32, retry, (480 - 36) / 2, (272 - 32) / 2 - 10);
    if (score > hi_score)
        hi_score = score;
    score = 0;
    //NumCtler::PrintNumber(0, unit_num_y, ob.size());
    sceDisplayWaitVblankStart();
    flipScreen();

    while (KeyDetection() != CROSS)
    {
        game.ReadKey();
    }
    while (ob.size())
        ob.erase(ob.begin());
    Obstacle first;
    first.CountX();
    ob.push_back(first);
}
void GameControl::LoadObstacle()
{
    char bf[20][200];
    for (int i = 0; i < 11; i++)
    {
        sprintf(bf[i], "obstacles\\ob%d.png", i + 1);
        obstacle[i] = loadImage(bf[i]);
    }
}
void GameControl::PrintBackGround()
{

    print(0, 0, 480, 272, background, 0, 0);
    ground_x -= game_speed;
    if (ground_x < -480)
    {
        ground_type1++;
        ground_x += 480;
    }
    ground_type1 %= 4;
    ground_type2 = (ground_type1 + 1) % 4;
    ground_type3 = (ground_type2 + 1) % 4;
    print(0, 0, 480, 12, ground[ground_type1], ground_x, ground_y);
    print(0, 0, 480, 12, ground[ground_type2], ground_x + 480, ground_y);
    print(0, 0, 480, 12, ground[ground_type3], ground_x + 480 * 2, ground_y);

    /* print(0, 0, 480, 272, background, 0, 0);
    ground_x = (time * ground_speed) % 480 * -1;
    if (ground_x == 0)
        ++ground_type;
    int j = ground_type % 4;
    int i = (j + 1) % 4;
    print(0, 0, 480, 12, ground[j], ground_x, ground_y);
    print(0, 0, 480, 12, ground[i], ground_x + 480, ground_y);
 */
}
void GameControl::LoadBackGround()
{
    char bf[200];
    sprintf(bf, "background\\score_back.png");
    scoreback = loadImage(bf);

    char hi[2][200];
    sprintf(hi[0], "background\\H.png");
    sprintf(hi[1], "background\\I.png");
    H = loadImage(hi[0]);
    I = loadImage(hi[1]);

    char g[2][200];
    sprintf(g[0], "background\\gameover.png");
    sprintf(g[1], "background\\retry.png");
    game_over = loadImage(g[0]);
    retry = loadImage(g[1]);

    char bg[100];
    sprintf(bg, "background\\back.png");
    background = loadImage(bg);

    char grd[5][100];
    for (int i = 0; i < 5; i++)
    {
        sprintf(grd[i], "background\\ground%d.png", i + 1);
        ground[i] = loadImage(grd[i]);
    }
}
void GameControl::ScreenPrint()
{
    sceDisplayWaitVblankStart();
    flipScreen();
}
int GameControl::GetTime()
{
    return time;
}
void GameControl::RunGame()
{
    time++;
    if (time % 10 == 0)
        score++;
}
void GameControl::ReadKey()
{
    sceCtrlReadBufferPositive(&Key, 1);
}
int GameControl::KeyDetection()
{
    if (Key.Buttons != 0)
    {
        if (Key.Buttons & PSP_CTRL_SQUARE)
        {
            return SQUARE;
        }
        if (Key.Buttons & PSP_CTRL_TRIANGLE)
        {
            return TRIANGLE;
        }
        if (Key.Buttons & PSP_CTRL_CIRCLE)
        {
            return CIRCLE;
        }
        if (Key.Buttons & PSP_CTRL_CROSS)
        {
            return CROSS;
        }
        if (Key.Buttons & PSP_CTRL_UP)
        {
            return UP;
        }
        if (Key.Buttons & PSP_CTRL_DOWN)
        {
            return DOWN;
        }
        if (Key.Buttons & PSP_CTRL_LEFT)
        {
            return LEFT;
        }
        if (Key.Buttons & PSP_CTRL_RIGHT)
        {
            return RIGHT;
        }
        if (Key.Buttons & PSP_CTRL_LTRIGGER)
        {
            return LTRIGGER;
        }
        if (Key.Buttons & PSP_CTRL_RTRIGGER)
        {
            return RTRIGGER;
        }
        return 0;
    }
}
int GameControl::GetX()
{
    return ground_x;
}
void GameControl::PrintObstacle()
{
    for (int i = 0;; i++)
    {
        if (i >= ob.size())
            break;
        if (ob.at(i).ObDestroy())
        {
            ob.erase(ob.begin());
            i--;
            continue;
        }
        ob.at(i).CountX();
        ob.at(i).ObPrint();
    }
}
void GameControl::CreateObstacle()
{
    if (ob.back().JudgeDistance())
    {
        Obstacle tmp;
        for (int i = 0; i < ob.size(); i++)
        {
            if (ob.at(i).GetType() == tmp.GetType())
            {
                tmp.RandType();
                i = 0;
            }
        }
        ob.push_back(tmp);
    }
}
void GameControl::PrintScore()
{
    int x = 315;
    int y = 5;
    print(0, 0, 9, 11, H, x, y);
    x += unit_num_x;
    print(0, 0, 9, 11, I, x, y);

    x += 2 * unit_num_x;
    int num_tmp = hi_score;
    int num[10];
    memset(num, 0, sizeof(num));
    int num_i = 0;
    while (num_tmp >= 10)
    {
        num[num_i] = num_tmp % 10;
        num_tmp /= 10;
        num_i++;
    }
    num[num_i] = num_tmp;
    for (num_i = 4; num_i >= 0; num_i--)
    {
        print(0, 0, 9, 11, NumCtler::number[num[num_i]], x, y);
        x += unit_num_x;
    }

    x += unit_num_x;
    num_tmp = score;
    memset(num, 0, sizeof(num));
    num_i = 0;
    while (num_tmp >= 10)
    {
        num[num_i] = num_tmp % 10;
        num_tmp /= 10;
        num_i++;
    }
    num[num_i] = num_tmp;
    for (num_i = 4; num_i >= 0; num_i--)
    {
        print(0, 0, 9, 11, NumCtler::number[num[num_i]], x, y);
        x += unit_num_x;
    }

    print(0, 0, 100, 50, scoreback, 315, y);
}
void GameControl::LoadCloud()
{
    char bf[200];
    sprintf(bf, "background\\cloud.png");
    for (int i = 0; i < 50; i++)
    {
        icloud[i] = loadImage(bf);
    }
}
void GameControl::CreateCloud()
{
    int tx, ty;
    tx = rand() % 300 + 200;
    ty = rand() % 150 + 20;
    if (cl.back().cloud_x + tx < 480 + 46)
    {
        Cloud tmp;
        tmp.cloud_x = cl.back().cloud_x + tx;
        tmp.cloud_y = ty;
        cl.push_back(tmp);
    }
}
void GameControl::PrintCloud()
{
    for (int i = 0; i < cl.size(); ++i)
    {
        //cloud speed
        cl.at(i).cloud_x -= cl.at(i).speed;
        if (cl.at(i).cloud_x < -46)
        {
            cl.erase(cl.begin());
            continue;
        }
        print(0, 0, 46, 13, icloud[i], cl.at(i).cloud_x, cl.at(i).cloud_y);
    }
}

int main(int argc, char *argv[])
{
    // Random seed
    srand((unsigned)time(NULL));

    SetupCallbacks();
    initGraphics();
    pspDebugScreenInit();

    // Load all images
    dino.DinoLoadImage();
    game.LoadBackGround();
    game.LoadObstacle();
    game.LoadCloud();
    num.LoadNumbers();

    // Create the first obstacle and cloud
    Obstacle first;
    first.CountX();
    ob.push_back(first);
    Cloud fc;
    fc.cloud_x = 480;
    fc.cloud_y = rand() % 150;
    cl.push_back(fc);

    for (;;)
    {
        // Running game
        game.RunGame();
        dino.ReviseTime(game.GetTime());
        game.PrintBackGround();
        game.PrintScore();

        // cloud
        game.CreateCloud();
        game.PrintCloud();

        // Key detection

        game.ReadKey();
        if (game.KeyDetection() == RTRIGGER)
            dino.DinoFastRun(true);
        else
        {
            dino.DinoFastRun(false);
        }

        if (game.KeyDetection() == LTRIGGER)
            dino.StartJump(high);

        /*  switch (game.KeyDetection())
        {
        case UP:
            dino.StartJump(high);
            break;
        case RIGHT:
            game_speed = 7;
            break;
        default:
            break;
        } */

        // Jump detection
        dino.DinoJump();

        /* if (game.KeyDetection() == DOWN)
            for (int i = 0;;)
                i++; */

        // Managing obstacles
        game.CreateObstacle();

        // Print to screen
        game.PrintObstacle(); //Judge
        dino.DinoAnimation();
        //NumCtler::PrintNumber(0, unit_num_y, ob.size());

        // Display
        game.ScreenPrint();
    }
    sceKernelSleepThread();
    return 0;
}
