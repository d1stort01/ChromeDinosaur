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

const bool low = false;
const bool high = true;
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

class NumCtler
{
private:
public:
    static Image *number[10];
    void LoadNumbers()
    {
        char num[10][200];
        for (int i = 0; i < 10; i++)
        {
            sprintf(num[i], "numbers\\%d.png", i);
            NumCtler::number[i] = loadImage(num[i]);
        }
    }
    static void PrintNumber(int x, int y, int n)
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
};
Image *NumCtler::number[10];

class Obstacle
{
private:
    int ob_x = 0;
    int type = rand() % 11;
    int distance = rand() % 250 + 150;
    int initial;

public:
    void RandType()
    {
        type = rand() % 11;
    }
    void GetInitial(int n)
    {
        initial = n;
    }
    void CountX(int time)
    {
        ob_x = 480 - (time - initial);
    }
    bool ObDestroy()
    {
        return ob_x < -480;
    }
    bool JudgeDistance()
    {
        return 480 - ob_x > distance;
    }
    void ObPrint()
    {
        if (type < 6)
        {
            print(0, 0, 17, 35, obstacle[type], ob_x, 193);
            Dinosaur::GameCollider(obstacle[type], ob_x, 193);
            NumCtler::PrintNumber(ob_x, 180, ob_x);
        }
        else if (type < 10)
        {
            print(0, 0, 25, 50, obstacle[type], ob_x, 179);
            Dinosaur::GameCollider(obstacle[type], ob_x, 179);
            NumCtler::PrintNumber(ob_x, 160, ob_x);
        }
        else
        {
            print(0, 0, 51, 50, obstacle[type], ob_x, 178);
            Dinosaur::GameCollider(obstacle[type], ob_x, 178);
            NumCtler::PrintNumber(ob_x, 168, ob_x);
        }
    }
    int GetType()
    {
        return type;
    }
    int GetX()
    {
        return ob_x;
    }
};

vector<Obstacle> ob;

class GameControl
{
private:
    int ground_type = 0;
    int ground_x = 0;
    int ground_y = 215;
    int time = 0;
    int ground_speed = 5;
    Image *background;
    Image *ground[5];
    static SceCtrlData Key;

public:
    static void GameOver()
    {
        int wait = 0;
        while (KeyDetection() != CROSS)
        {
            wait++;
        }
    }
    void LoadObstacle()
    {
        char bf[20][200];
        for (int i = 0; i < 11; i++)
        {
            sprintf(bf[i], "obstacles\\ob%d.png", i + 1);
            obstacle[i] = loadImage(bf[i]);
        }
    }
    void PrintBackGround()
    {
        print(0, 0, 480, 272, background, 0, 0);
        ground_x = (time * ground_speed) % 480 * -1;
        if (ground_x == 0)
            ++ground_type;
        int j = ground_type % 4;
        int i = (j + 1) % 4;
        print(0, 0, 480, 12, ground[j], ground_x, ground_y);
        print(0, 0, 480, 12, ground[i], ground_x + 480, ground_y);
    }
    void LoadBackGround()
    {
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
    void ScreenPrint()
    {
        sceDisplayWaitVblankStart();
        flipScreen();
    }
    int GetTime()
    {
        return time;
    }
    void RunGame()
    {
        time++;
    }
    static int KeyDetection()
    {
        sceCtrlReadBufferPositive(&Key, 1);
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
        }
    }
    int GetX()
    {
        return ground_x;
    }
    int GetSpeed()
    {
        return ground_speed;
    }
    void PrintObstacle()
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
            ob.at(i).CountX(ground_speed * time);
            ob.at(i).ObPrint();
        }
    }
    void CreateObstacle()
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
            tmp.GetInitial(ground_speed * time);
            ob.push_back(tmp);
        }
    }
};
SceCtrlData GameControl::Key;

class Dinosaur
{
private:
    int dino_x = 50;
    static int dino_y;
    int dino_run = 0;
    int const_jump_force = 5;
    int jump_force = const_jump_force;
    int jump_limit = 10;
    float gravity = 0.35;
    int jump_time = 0;
    Image *dino_jump;
    Image *dino_dead;
    Image *dino_run1;
    Image *dino_run2;
    Image *dino_blink1;
    Image *dino_blink2;
    bool jumping = false;
    bool running = true;
    static int coll[11][12];

public:
    static bool Collide(int a1, int a2, int a3, int a4, int b1, int b2, int b3, int b4)
    {
        a3 += a1;
        a4 += a2;
        b3 += b1;
        b4 += b2;
        //print(0, 0, 46, 13, icloud[8], a1, a2);
        if (b1 < a3 && b2 < a4 && a1 < b3 && a2 < b4)
            return true;
        return false;
    }
    static bool DinoCollider(int dy, int x, int y, int h, int w)
    {
        if (Collide(50 + 22, dy + 2, 20, 15, x, y, h, w) ||
            Collide(50 + 2, dy + 17, 32, 8, x, y, h, w) ||
            Collide(50 + 12, dy + 33, 14, 12, x, y, h, w) ||
            Collide(50 + 2, dy + 25, 28, 8, x, y, h, w))
            return false;
        //print(0, 0, 46, 13, icloud[8], 0, 0);
        return true;
    }
    static void GameCollider(int n, int x, int y)
    {
        int i = 0;
        while (i < 12)
        {
            if (!DinoCollider(dino_y, x + coll[n][i++], y + coll[n][i++], coll[n][i++], coll[n][i++]))
                GameControl::GameOver();
        }
    }
    void DinoLoadImage()
    {
        char dino_bf[100][20];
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
    }
    void StartJump(bool b)
    {
        if (b && jump_force <= jump_limit)
            jump_force++;
        if (jumping)
            return;
        jumping = true;
        running = false;
    }
    void DinoAnimation()
    {
        int y = 180 - dino_y;
        NumCtler::PrintNumber(55, 160 - dino_y, dino_y);

        if (jumping)
        {
            print(0, 0, 44, 47, dino_jump, 50, y);
            return;
        }

        if (dino_run < 5)
        {
            print(0, 0, 44, 47, dino_run1, 50, y);
        }
        else
        {
            print(0, 0, 44, 47, dino_run2, 50, y);
        }
    }
    void ReviseY(int n)
    {
        dino_y = n;
    }
    void ReviseTime(int n)
    {
        dino_run = n % 10;
    }
    void DinoJump()
    {
        if (jumping)
        {
            dino_y = (jump_force - gravity * jump_time) * jump_time;
            jump_time++;
            if (dino_y < 0)
            {
                jump_force = const_jump_force;
                dino_y = 0;
                jump_time = 0;
                jumping = false;
                running = true;
            }
        }
    }
    int GetY()
    {
        return dino_y;
    }
};
int Dinosaur::dino_y = 0;
int Dinosaur::coll[11][12] = {
    //1
    {6, 1, 5, 33,
     1, 9, 3, 14,
     13, 5, 3, 14},
    //2
    {6, 1, 5, 33,
     1, 9, 3, 14,
     13, 5, 3, 14},
    //3
    {6, 1, 5, 33,
     1, 5, 4, 12,
     13, 5, 3, 16},
    //4
    {6, 1, 5, 33,
     1, 9, 3, 14,
     13, 5, 3, 14},
    //5
    {6, 1, 5, 33,
     1, 4, 3, 20,
     13, 8, 3, 18},
    //6
    {6, 1, 5, 33,
     1, 4, 3, 15,
     13, 5, 3, 16},
    //7
    {9, 1, 7, 46,
     1, 13, 5, 19,
     19, 11, 5, 20},
    //8
    {9, 1, 7, 46,
     1, 13, 5, 19,
     19, 11, 4, 20},
    //9
    {9, 1, 7, 46,
     1, 6, 5, 20,
     19, 11, 5, 20},
    //10
    {9, 1, 7, 46,
     1, 13, 5, 20,
     19, 12, 4, 20},
    //11
    {17, 4, 4, 17,
     7, 2, 35, 46,
     45, 12, 5, 19},
};

Dinosaur dino;
GameControl game;
NumCtler num;

int main(int argc, char *argv[])
{
    srand((unsigned)time(NULL));

    SetupCallbacks();
    initGraphics();
    pspDebugScreenInit();

    dino.DinoLoadImage();
    game.LoadBackGround();
    game.LoadObstacle();
    Obstacle first;
    first.GetInitial(0);
    first.CountX(0);
    ob.push_back(first);
    num.LoadNumbers();
    for (;;)
    {
        game.RunGame();
        dino.ReviseTime(game.GetTime());

        if (game.KeyDetection() == UP)
            dino.StartJump(high);
        dino.DinoJump();

        /* if (game.KeyDetection() == DOWN)
            for (int i = 0;;)
                i++; */

        game.PrintBackGround();
        game.CreateObstacle();

        dino.DinoAnimation();
        game.PrintObstacle();
        NumCtler::PrintNumber(0, 0, game.GetTime());
        NumCtler::PrintNumber(0, unit_num_y, ob.size());

        game.ScreenPrint();
    }
    sceKernelSleepThread();
    return 0;
}
