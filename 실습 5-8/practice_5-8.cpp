#include <Windows.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#pragma comment(lib, "msimg32.lib")

#define CHAR_LIMIT 40
#define OBSTACLE_LIMIT 3

#define TIMER_CHAR 1
#define CHAR_FRAME 16

typedef struct {
    float x, y;
    float speed;
    int frame;
    BOOL isAttach;
    int animRow;
} CHARS;

typedef struct {
    RECT rect;
    BOOL isActive;
    BOOL isDragging;
} OBSTACLE;

// 윈도우
int Wnd_W, Wnd_H;

// 캐릭터 전역변수
CHARS g_char[CHAR_LIMIT];

// 장애물 전역변수
OBSTACLE g_obstacles[OBSTACLE_LIMIT];

// 배경 이미지 관련 BMP 변수
HBITMAP g_hBgBmp;
int g_bgW, g_bgH;

// 캐릭터 관련 BMP 변수
HBITMAP g_hCharBmp;
int g_charW, g_charH;

// 장애물 관련 BMP 변수
HBITMAP g_hObstacleBmp;
int g_obstacleW, g_obstacleH;

// 전방선언
void LoadBgImage();
void LoadCharImage();
void LoadObstacleImage();

BOOL IsPositionInvalid(RECT targetRect);
void InitChar();
void InitObstacle();

void UpdateGame(HWND hWnd, CHARS* g_char);
void MoveChar();

void HandleObstacleCollision();

void DrawGame(HWND hWnd, HDC hDC);
void DrawCharAnim(HDC hDC, CHARS* g_char);
void DrawObstacle(HDC hDC, OBSTACLE* g_obstacle);

void OnTimer(HWND hWnd, UINT_PTR id);

void HandleKey(HWND hWnd, int key);
void HandleRButtonDown(HWND hWnd, int x, int y);
void HandleLButtonDown(HWND hWnd, int x, int y);
void HandleMouseMove(int x, int y);
void HandleLButtonUp();

// 이미지 로드
void LoadBgImage() {
    g_hBgBmp = (HBITMAP)LoadImage(NULL, L"back.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBgBmp) {
        BITMAP bgBmp;
        GetObject(g_hBgBmp, sizeof(BITMAP), &bgBmp);

        g_bgW = bgBmp.bmWidth;
        g_bgH = bgBmp.bmHeight;
    }
}

void LoadCharImage() {
    g_hCharBmp = (HBITMAP)LoadImage(NULL, L"char.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hCharBmp) {
        BITMAP charBmp;
        GetObject(g_hCharBmp, sizeof(BITMAP), &charBmp);

        g_charW = charBmp.bmWidth / 7;
        g_charH = charBmp.bmHeight / 2;
    }
}

void LoadObstacleImage() {
    g_hObstacleBmp = (HBITMAP)LoadImage(NULL, L"tile1.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hObstacleBmp) {
        BITMAP obstacleBmp;
        GetObject(g_hObstacleBmp, sizeof(BITMAP), &obstacleBmp);

        g_obstacleW = obstacleBmp.bmWidth;
        g_obstacleH = obstacleBmp.bmHeight;
    }
}

// 지정한 사각형이 장애물이나 캐릭터 안전구역과 겹치는지 체크하는 함수
BOOL IsPositionInvalid(RECT targetRect) {
    int safeX = Wnd_W;
    int safeY = g_charH;

    RECT safeRect = { 0, 0, safeX, safeY };
    RECT dummy;

    if (IntersectRect(&dummy, &targetRect, &safeRect)) return TRUE;

    for (int j = 0; j < OBSTACLE_LIMIT; j++) {
        if (IntersectRect(&dummy, &targetRect, &g_obstacles[j].rect)) return TRUE;
    }

    return FALSE;
}

// 초기화
void InitChar() {
    for (int i = 0; i < CHAR_LIMIT; i++) {
        g_char[i].x = (float)(rand() % (Wnd_W - g_charW));
        g_char[i].y = (float)g_charH / 2;
        g_char[i].speed = 0;
        g_char[i].frame = 0;
        g_char[i].isAttach = FALSE;
        g_char[i].animRow = 0;
    }
}

void InitObstacle() {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        while (TRUE) {
            int wallW = rand() % 101 + 100;
            int wallH = rand() % 51 + 100;

            int left = rand() % (Wnd_W - wallW);
            int top = rand() % (Wnd_H - g_charH - wallH);
            int right = left + wallW;
            int bottom = top + wallH;

            RECT targetRect = { left, top, right, bottom };

            if (IsPositionInvalid(targetRect)) continue;

            SetRect(&g_obstacles[i].rect, left, top, right, bottom);
            g_obstacles[i].isActive = TRUE;
            g_obstacles[i].isDragging = FALSE;

            break;
        }
    }
}

// 게임 로직 및 업데이트
void UpdateGame(HWND hWnd, CHARS* g_char) {
    if (g_char->animRow == 0) g_char->frame = (g_char->frame + 1) % 6;
    else g_char->frame = (g_char->frame + 1) % 7;
    MoveChar();
}

void HandleObstacleCollision() {
    for (int i = 0; i < CHAR_LIMIT; i++) {
        if (g_char[i].isAttach) continue;

        RECT bRect = { (int)g_char[i].x - g_charW / 6, (int)g_char[i].y - g_charH / 2, (int)g_char[i].x + g_charW / 6, (int)g_char[i].y + g_charH / 2 };

        RECT dummy;
        for (int j = 0; j < OBSTACLE_LIMIT; j++) {
            if (!g_obstacles[j].isActive) continue;

            if (IntersectRect(&dummy, &bRect, &g_obstacles[j].rect)) {
                g_char[i].isAttach = TRUE;
                g_char[i].speed = 0.0f;
                g_char[i].animRow = 1;
                g_char[i].frame = 0;

                break;
            }
        }
    }
}

void MoveChar() {
    for (int i = 0; i < CHAR_LIMIT; i++) {
        if (g_char[i].isAttach) {
            BOOL isFloorAlive = FALSE;

            RECT bRect = { (int)g_char[i].x - g_charW / 6, (int)g_char[i].y - g_charH / 2, (int)g_char[i].x + g_charW / 6, (int)g_char[i].y + g_charH / 2 };

            RECT dummy;
            for (int j = 0; j < OBSTACLE_LIMIT; j++) {
                if (g_obstacles[j].isActive && IntersectRect(&dummy, &bRect, &g_obstacles[j].rect)) {
                    isFloorAlive = TRUE;
                    break;
                }
            }

            if (!isFloorAlive) {
                g_char[i].isAttach = TRUE;
                g_char[i].animRow = 0;
                g_char[i].frame = 0;
            }

            if (g_char[i].isAttach) continue;
        }

        HandleObstacleCollision();

        if (!g_char[i].isAttach) {
            g_char[i].speed = (float)(rand() % 2);
            g_char[i].y += g_char[i].speed;

            if (g_char[i].y > Wnd_H) {
                g_char[i].isAttach = FALSE;
                g_char[i].y = -10.0f;
                g_char[i].animRow = 0;
            }
        }
    }
}

// 화면 렌더링 함수 (더블 버퍼링 적용)
void DrawGame(HWND hWnd, HDC hDC) {
    RECT rect;
    GetClientRect(hWnd, &rect);

    HDC hMemDC = CreateCompatibleDC(hDC);
    HBITMAP hMemBitmap = CreateCompatibleBitmap(hDC, rect.right, rect.bottom);
    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hMemBitmap);

    // 배경 이미지 그리기
    if (g_hBgBmp) {
        HDC hBgDC = CreateCompatibleDC(hMemDC);
        HBITMAP hOldBgBmp = (HBITMAP)SelectObject(hBgDC, g_hBgBmp);

        StretchBlt(hMemDC, 0, 0, rect.right, rect.bottom, hBgDC, 0, 0, g_bgW, g_bgH, SRCCOPY);

        SelectObject(hBgDC, hOldBgBmp);
        DeleteDC(hBgDC);
    }

    // 캐릭터 그리기
    for (int i = 0; i < CHAR_LIMIT; i++)
        DrawCharAnim(hMemDC, &g_char[i]);

    // 장애물 그리기
    for (int i = 0; i < OBSTACLE_LIMIT; i++)
        DrawObstacle(hMemDC, &g_obstacles[i]);

    BitBlt(hDC, 0, 0, rect.right, rect.bottom, hMemDC, 0, 0, SRCCOPY);

    SelectObject(hMemDC, hOldBitmap);
    DeleteDC(hMemDC);
    DeleteObject(hMemBitmap);
}

// 캐릭터 그리기
void DrawCharAnim(HDC hDC, CHARS* g_char) {
    if (g_hCharBmp) {
        int srcX = (int)g_char->frame * g_charW;
        int srcY = (int)g_char->animRow * g_charH;

        int destX = (int)g_char->x - (g_charW / 2);
        int destY = (int)g_char->y - (g_charH / 2);

        HDC hCharDC = CreateCompatibleDC(hDC);
        HBITMAP hOldCharBmp = (HBITMAP)SelectObject(hCharDC, g_hCharBmp);

        TransparentBlt(hDC, destX, destY, g_charW, g_charH, hCharDC, srcX, srcY, g_charW, g_charH, RGB(0, 0, 0));

        SelectObject(hCharDC, hOldCharBmp);
        DeleteDC(hCharDC);
    }
}

void DrawObstacle(HDC hDC, OBSTACLE* g_obstacles) {
    if (g_hObstacleBmp) {
        if (!g_obstacles->isActive) return;

        int width = g_obstacles->rect.right - g_obstacles->rect.left;
        int height = g_obstacles->rect.bottom - g_obstacles->rect.top;

        HDC hObstacleDC = CreateCompatibleDC(hDC);
        HBITMAP hOldObstacleBmp = (HBITMAP)SelectObject(hObstacleDC, g_hObstacleBmp);

        StretchBlt(hDC, g_obstacles->rect.left, g_obstacles->rect.top, width, height, hObstacleDC, 0, 0, g_obstacleW, g_obstacleH, SRCCOPY);

        SelectObject(hObstacleDC, hOldObstacleBmp);
        DeleteDC(hObstacleDC);
    }
}

// 타이머
void OnTimer(HWND hWnd, UINT_PTR id) {
    if (id == TIMER_CHAR) {
        for (int i = 0; i < CHAR_LIMIT; i++) UpdateGame(hWnd, &g_char[i]);
    }

    InvalidateRect(hWnd, NULL, FALSE);
}

// 키보드 입력
void HandleKey(HWND hWnd, int key) {
    switch (key) {
    case 'P': SetTimer(hWnd, TIMER_CHAR, CHAR_FRAME, NULL); break;
    case 'D':
        InitObstacle();
        for (int i = 0; i < CHAR_LIMIT; i++) {
            g_char[i].isAttach = FALSE;
            g_char[i].animRow = 0;
        }
        break;
    case 'Q': DestroyWindow(hWnd); break;
    }
}

void HandleLButtonDown(HWND hWnd, int x, int y) {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        if (!g_obstacles[i].isActive) continue;

        POINT pt = { x,y };
        if (PtInRect(&g_obstacles[i].rect, pt)) {
            g_obstacles[i].isDragging = TRUE;

            InvalidateRect(hWnd, NULL, FALSE);
            break;
        }
    }
}

void HandleMouseMove(int x, int y) {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        if (g_obstacles[i].isDragging) {

            int width = g_obstacles[i].rect.right - g_obstacles[i].rect.left;
            int height = g_obstacles[i].rect.bottom - g_obstacles[i].rect.top;

            int newLeft = x - (width / 2);
            int newTop = y - (height / 2);

            int deltaY = newTop - g_obstacles[i].rect.top;

            for (int j = 0; j < CHAR_LIMIT; j++) {
                if (g_char[j].isAttach) {
                    RECT bRect = { (int)g_char[j].x - g_charW / 6,  (int)g_char[j].y - g_charH / 2,   (int)g_char[j].x + g_charW / 6,  (int)g_char[j].y + g_charH / 2 };
                    RECT dummy;

                    if (IntersectRect(&dummy, &bRect, &g_obstacles[i].rect)) {
                        g_char[j].y += deltaY;
                    }
                    if (bRect.left > g_obstacles[i].rect.right || bRect.right < g_obstacles[i].rect.left) {
                        g_char[j].isAttach = FALSE;
                        g_char[j].animRow = 0;
                    }
                }
            }

            g_obstacles[i].rect.left = newLeft;
            g_obstacles[i].rect.top = newTop;
            g_obstacles[i].rect.right = newLeft + width;
            g_obstacles[i].rect.bottom = newTop + height;
        }
    }
}

void HandleLButtonUp() {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        g_obstacles[i].isDragging = FALSE;
        break;
    }
}

void HandleRButtonDown(HWND hWnd, int x, int y) {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        POINT pt = { x,y };

        if (PtInRect(&g_obstacles[i].rect, pt)) {
            g_obstacles[i].isActive = FALSE;
            for (int j = 0; j < CHAR_LIMIT; j++) {
                g_char[j].animRow = 0;
                g_char[j].isAttach = FALSE;
            }
            InvalidateRect(hWnd, NULL, FALSE);
            break;
        }
    }
}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"Moving Char";
LPCTSTR lpszWindowName = L"실습 5-8 움직이는 캐릭터";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    HWND hWnd;
    MSG Message;
    WNDCLASSEX WndClass;
    g_hInst = hInstance;

    WndClass.cbSize = sizeof(WndClass);
    WndClass.style = CS_HREDRAW | CS_VREDRAW;
    WndClass.lpfnWndProc = (WNDPROC)WndProc;
    WndClass.cbClsExtra = 0;
    WndClass.cbWndExtra = 0;
    WndClass.hInstance = hInstance;
    WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    WndClass.lpszMenuName = NULL;
    WndClass.lpszClassName = lpszClass;
    WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassEx(&WndClass);
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_POPUP | WS_VISIBLE, 0, 0, screenW, screenH, NULL, NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }
    return Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    PAINTSTRUCT ps;
    HDC hDC;

    switch (message) {
    case WM_CREATE: {
        srand((unsigned int)time(NULL));
        Wnd_W = GetSystemMetrics(SM_CXSCREEN);
        Wnd_H = GetSystemMetrics(SM_CYSCREEN);

        LoadBgImage();
        LoadCharImage();
        LoadObstacleImage();
        InitChar();
        InitObstacle();

        break;
    }

    case WM_TIMER:
        OnTimer(hWnd, (UINT_PTR)wParam);
        break;

    case WM_KEYDOWN:
        HandleKey(hWnd, (int)wParam);
        break;

    case WM_LBUTTONDOWN:
        HandleLButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_MOUSEMOVE:
        HandleMouseMove(LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_LBUTTONUP:
        HandleLButtonUp();
        break;

    case WM_RBUTTONDOWN:
        HandleRButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_PAINT: {
        hDC = BeginPaint(hWnd, &ps);
        DrawGame(hWnd, hDC);
        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
        if (g_hBgBmp) DeleteObject(g_hBgBmp);
        if (g_hCharBmp) DeleteObject(g_hCharBmp);
        if (g_hObstacleBmp) DeleteObject(g_hObstacleBmp);
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}