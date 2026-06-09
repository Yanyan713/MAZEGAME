
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <gl/GL.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#define MAZE_W 21
#define MAZE_H 21

#define PI 3.1415926535f
#define CHEAT 1

static HWND g_hwnd;
static HDC g_hdc;
static HGLRC g_glrc;

static int running = 1;
static int keys[256];

typedef struct
{
    float x;
    float y;
    float z;

    float yaw;
    float pitch;

} Camera;

static Camera cam =
{
    1.5f,
    1.0f,
    1.5f,
    0.0f,
    0.0f
};

static int maze[MAZE_H][MAZE_W];

static int exitX;
static int exitY;

static int won = 0;

static float velY = 0.0f;
static int onGround = 1;

static int flyMode = 0;

static DWORD lastJumpPress = 0;

float deg2rad(float d)
{
    return d * PI / 180.0f;
}

float dist2d(
    float x1,
    float z1,
    float x2,
    float z2)
{
    float dx = x2 - x1;
    float dz = z2 - z1;

    return sqrtf(dx*dx + dz*dz);
}

void perspective(
    float fov,
    float aspect,
    float zn,
    float zf)
{
    float ymax =
        zn * tanf(
            fov * PI / 360.0f);

    float xmax =
        ymax * aspect;

    glFrustum(
        -xmax,
         xmax,
        -ymax,
         ymax,
         zn,
         zf);
}

void shuffle(
    int* a,
    int n)
{
    int i;

    for(i=n-1;i>0;i--)
    {
        int j =
            rand()%(i+1);

        int t=a[i];
        a[i]=a[j];
        a[j]=t;
    }
}

int inside(
    int x,
    int y)
{
    return
        x>0 &&
        y>0 &&
        x<MAZE_W-1 &&
        y<MAZE_H-1;
}

void carve(
    int x,
    int y)
{
    int dirs[4]={0,1,2,3};

    shuffle(dirs,4);

    maze[y][x]=0;

    int i;

    for(i=0;i<4;i++)
    {
        int dx=0;
        int dy=0;

        switch(dirs[i])
        {
            case 0: dx= 2; break;
            case 1: dx=-2; break;
            case 2: dy= 2; break;
            case 3: dy=-2; break;
        }

        int nx=x+dx;
        int ny=y+dy;

        if(!inside(nx,ny))
            continue;

        if(maze[ny][nx])
        {
            maze[y+dy/2][x+dx/2]=0;
            carve(nx,ny);
        }
    }
}

void generateMaze(void)
{
    int x,y;

    for(y=0;y<MAZE_H;y++)
    {
        for(x=0;x<MAZE_W;x++)
        {
            maze[y][x]=1;
        }
    }

    carve(1,1);

    exitX = MAZE_W-2;
    exitY = MAZE_H-2;
}

int isWall(
    float x,
    float z)
{
    int mx =
        (int)floorf(x);

    int mz =
        (int)floorf(z);

    if(mx<0 || mz<0)
        return 1;

    if(mx>=MAZE_W ||
       mz>=MAZE_H)
        return 1;

    return maze[mz][mx];
}

void movePlayer(
    float dx,
    float dz)
{
    float nx =
        cam.x + dx;

    float nz =
        cam.z + dz;

    if(!isWall(nx,cam.z))
        cam.x = nx;

    if(!isWall(cam.x,nz))
        cam.z = nz;
}

void updatePhysics(
    float dt)
{
    if(flyMode)
    {
        if(keys[VK_SPACE])
            cam.y += 4.0f*dt;

        if(keys['C'])
            cam.y -= 4.0f*dt;

        return;
    }

    velY -= 15.0f * dt;

    cam.y += velY * dt;

    if(cam.y < 1.0f)
    {
        cam.y = 1.0f;
        velY = 0.0f;
        onGround = 1;
    }
}

void updatePlayer(
    float dt)
{
    float speed =
        3.0f * dt;

    float yaw =
        deg2rad(cam.yaw);

    float fx =
        -sinf(yaw);

    float fz =
        -cosf(yaw);

    float rx =
        cosf(yaw);

    float rz =
        -sinf(yaw);

    if(keys['Z'])
        movePlayer(
            fx*speed,
            fz*speed);

    if(keys['S'])
        movePlayer(
            -fx*speed,
            -fz*speed);

    if(keys['Q'])
        movePlayer(
            -rx*speed,
            -rz*speed);

    if(keys['D'])
        movePlayer(
            rx*speed,
            rz*speed);

    static int jumpPressed=0;

    if(keys[VK_SPACE])
    {
        if(!jumpPressed)
        {
            jumpPressed=1;

            DWORD now =
                GetTickCount();

#if CHEAT
            if(now-lastJumpPress < 300)
            {
                flyMode =
                    !flyMode;
            }
#endif

            lastJumpPress=now;

            if(onGround &&
               !flyMode)
            {
                velY = 6.0f;
                onGround = 0;
            }
        }
    }
    else
    {
        jumpPressed=0;
    }

    if((int)cam.x==exitX &&
       (int)cam.z==exitY)
    {
        won = 1;
    }
}

void restartGame(void)
{
    generateMaze();

    cam.x = 1.5f;
    cam.y = 1.0f;
    cam.z = 1.5f;

    cam.yaw = 0;
    cam.pitch = 0;

    velY = 0;
    onGround = 1;

    flyMode = 0;

    won = 0;
}

LRESULT CALLBACK WndProc(
    HWND hwnd,
    UINT msg,
    WPARAM wp,
    LPARAM lp)
{
    switch(msg)
    {
        case WM_DESTROY:

            running=0;
            PostQuitMessage(0);
            return 0;

        case WM_KEYDOWN:

            keys[wp&255]=1;
            return 0;

        case WM_KEYUP:

            keys[wp&255]=0;
            return 0;
    }

    return DefWindowProc(
        hwnd,
        msg,
        wp,
        lp);
}
void drawCube(
    float x,
    float y,
    float z,
    float brightness)
{
    float h = 0.5f;

    glColor3f(
        0.65f * brightness,
        0.65f * brightness,
        0.65f * brightness);

    glBegin(GL_QUADS);

    glVertex3f(x-h,y-h,z+h);
    glVertex3f(x+h,y-h,z+h);
    glVertex3f(x+h,y+h,z+h);
    glVertex3f(x-h,y+h,z+h);

    glVertex3f(x+h,y-h,z-h);
    glVertex3f(x-h,y-h,z-h);
    glVertex3f(x-h,y+h,z-h);
    glVertex3f(x+h,y+h,z-h);

    glVertex3f(x-h,y-h,z-h);
    glVertex3f(x-h,y-h,z+h);
    glVertex3f(x-h,y+h,z+h);
    glVertex3f(x-h,y+h,z-h);

    glVertex3f(x+h,y-h,z+h);
    glVertex3f(x+h,y-h,z-h);
    glVertex3f(x+h,y+h,z-h);
    glVertex3f(x+h,y+h,z+h);

    glVertex3f(x-h,y+h,z+h);
    glVertex3f(x+h,y+h,z+h);
    glVertex3f(x+h,y+h,z-h);
    glVertex3f(x-h,y+h,z-h);

    glVertex3f(x-h,y-h,z-h);
    glVertex3f(x+h,y-h,z-h);
    glVertex3f(x+h,y-h,z+h);
    glVertex3f(x-h,y-h,z+h);

    glEnd();
}

void updateMouse(void)
{
    RECT r;

    GetClientRect(
        g_hwnd,
        &r);

    POINT center;

    center.x =
        (r.right-r.left)/2;

    center.y =
        (r.bottom-r.top)/2;

    ClientToScreen(
        g_hwnd,
        &center);

    POINT p;

    GetCursorPos(&p);

    int dx =
        p.x-center.x;

    int dy =
        p.y-center.y;

    cam.yaw -= dx * 0.15f;
    cam.pitch -= dy * 0.15f;

    if(cam.pitch > 89)
        cam.pitch = 89;

    if(cam.pitch < -89)
        cam.pitch = -89;

    SetCursorPos(
        center.x,
        center.y);
}

void renderScene(
    int width,
    int height)
{
    glViewport(
        0,
        0,
        width,
        height);

    if(won)
    {
        glClearColor(
            0.0f,
            0.6f,
            0.0f,
            1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT);

        SetWindowText(
            g_hwnd,
            "VICTORY !  Press R to restart");

        SwapBuffers(
            g_hdc);

        return;
    }

    glClearColor(
        0,
        0,
        0,
        1);

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT);

    glEnable(
        GL_DEPTH_TEST);

    glMatrixMode(
        GL_PROJECTION);

    glLoadIdentity();

    perspective(
        70.0f,
        (float)width /
        (float)height,
        0.1f,
        100.0f);

    glMatrixMode(
        GL_MODELVIEW);

    glLoadIdentity();

    glRotatef(
        -cam.pitch,
        1,0,0);

    glRotatef(
        -cam.yaw,
        0,1,0);

    glTranslatef(
        -cam.x,
        -cam.y,
        -cam.z);

    glColor3f(
        0.20f,
        0.20f,
        0.20f);

    glBegin(GL_QUADS);

    glVertex3f(0,0,0);
    glVertex3f(MAZE_W,0,0);
    glVertex3f(MAZE_W,0,MAZE_H);
    glVertex3f(0,0,MAZE_H);

    glEnd();

    glColor3f(
        0.0f,
        1.0f,
        0.0f);

    glBegin(GL_QUADS);

    glVertex3f(exitX,0.01f,exitY);
    glVertex3f(exitX+1,0.01f,exitY);
    glVertex3f(exitX+1,0.01f,exitY+1);
    glVertex3f(exitX,0.01f,exitY+1);

    glEnd();

    int x,y;

    for(y=0;y<MAZE_H;y++)
    {
        for(x=0;x<MAZE_W;x++)
        {
            if(!maze[y][x])
                continue;

            float d =
                dist2d(
                    cam.x,
                    cam.z,
                    x+0.5f,
                    y+0.5f);

            float b =
                1.2f - d/5.0f;

            if(b < 0.05f)
                b = 0.05f;

            drawCube(
                x+0.5f,
                0.5f,
                y+0.5f,
                b);
        }
    }

    SwapBuffers(
        g_hdc);
}

int createGLWindow(
    HINSTANCE hInst)
{
    WNDCLASS wc;

    ZeroMemory(
        &wc,
        sizeof(wc));

    wc.style =
        CS_OWNDC;

    wc.lpfnWndProc =
        WndProc;

    wc.hInstance =
        hInst;

    wc.lpszClassName =
        "MazeClass";

    if(!RegisterClass(&wc))
        return 0;

    g_hwnd =
        CreateWindow(
            "MazeClass",
            "Maze",
            WS_OVERLAPPEDWINDOW|
            WS_VISIBLE,
            100,
            100,
            1024,
            768,
            NULL,
            NULL,
            hInst,
            NULL);

    if(!g_hwnd)
        return 0;

    g_hdc =
        GetDC(g_hwnd);

    PIXELFORMATDESCRIPTOR pfd;

    ZeroMemory(
        &pfd,
        sizeof(pfd));

    pfd.nSize =
        sizeof(pfd);

    pfd.nVersion =
        1;

    pfd.dwFlags =
        PFD_DRAW_TO_WINDOW|
        PFD_SUPPORT_OPENGL|
        PFD_DOUBLEBUFFER;

    pfd.iPixelType =
        PFD_TYPE_RGBA;

    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;

    int pf =
        ChoosePixelFormat(
            g_hdc,
            &pfd);

    SetPixelFormat(
        g_hdc,
        pf,
        &pfd);

    g_glrc =
        wglCreateContext(
            g_hdc);

    wglMakeCurrent(
        g_hdc,
        g_glrc);

    return 1;
}

int WINAPI WinMain(
    HINSTANCE hInst,
    HINSTANCE hPrev,
    LPSTR lpCmd,
    int nShow)
{
    srand(
        (unsigned)time(NULL));

    generateMaze();

    if(!createGLWindow(hInst))
        return 0;

    ShowCursor(FALSE);

    RECT r;

    GetClientRect(
        g_hwnd,
        &r);

    POINT center;

    center.x =
        (r.right-r.left)/2;

    center.y =
        (r.bottom-r.top)/2;

    ClientToScreen(
        g_hwnd,
        &center);

    SetCursorPos(
        center.x,
        center.y);

    DWORD last =
        GetTickCount();

    MSG msg;

    while(running)
    {
        while(PeekMessage(
            &msg,
            NULL,
            0,
            0,
            PM_REMOVE))
        {
            TranslateMessage(
                &msg);

            DispatchMessage(
                &msg);
        }

        DWORD now =
            GetTickCount();

        float dt =
            (float)(now-last)
            /1000.0f;

        last = now;

        updateMouse();
        updatePlayer(dt);
        updatePhysics(dt);

        if(won && keys['R'])
        {
            restartGame();

            SetWindowText(
                g_hwnd,
                "Maze");
        }

        GetClientRect(
            g_hwnd,
            &r);

        renderScene(
            r.right-r.left,
            r.bottom-r.top);
    }

    ShowCursor(TRUE);

    wglMakeCurrent(
        NULL,
        NULL);

    wglDeleteContext(
        g_glrc);

    ReleaseDC(
        g_hwnd,
        g_hdc);

    return 0;
}