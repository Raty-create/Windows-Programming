#include <windows.h>
#include <stdlib.h>
#include <time.h>
#include <wchar.h>
#include "resource.h"

#define BOARD_SIZE          6
#define BITMAP_SIZE         80
#define TIMER_ANIM          1
#define ANIM_SPEED          30

// 메모리 DC 및 비트맵 인덱스 정의
#define IDC_BACKBUFFER      0
#define IDC_BG              1
#define IDC_OBSTACLE        2
#define IDC_BLK_2           3
#define IDC_BLK_4           4
#define IDC_BLK_8           5
#define IDC_BLK_16          6
#define IDC_BLK_32          7
#define IDC_BLK_64          8
#define TOTAL_DC_COUNT      9

// 게임 상태 정의
#define STATE_START         0
#define STATE_PLAY          1
#define STATE_ANIM          2
#define STATE_WIN           3
#define STATE_LOSE          4

// 이동 방향 정의
#define DIR_NONE            0
#define DIR_LEFT            1
#define DIR_RIGHT           2
#define DIR_UP              3
#define DIR_DOWN            4

// 특수 블록 값 정의
#define BLOCK_EMPTY         0
#define BLOCK_OBSTACLE      -1

// 전역변수
HWND        g_hWnd;
HINSTANCE   g_hInst;
HDC         g_hMemDC[TOTAL_DC_COUNT];
HBITMAP     g_hBmp[TOTAL_DC_COUNT];
HBITMAP     g_hOldBmp[TOTAL_DC_COUNT];

// 게임 규칙 관련 변수
int         g_board[BOARD_SIZE][BOARD_SIZE];
BOOL        g_hasMergedThisTurn[BOARD_SIZE][BOARD_SIZE];
int         g_gameState = STATE_START;
int         g_targetScore = 64;
int         g_obstacleCount = 2;

// 마우스 드래그 및 애니메이션 제어
POINT       g_ptStart = { 0, 0 };
BOOL        g_isDragging = FALSE;
int         g_animDirection = DIR_NONE;
BOOL        g_overallMoved = FALSE;

// 반응형 레이아웃 변수
int         g_cellSize = 80;
int         g_boardStartX = 40;
int         g_boardStartY = 40;

// 전방 선언
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateAllMemDC(HDC hdc);
void DestroyAllMemDC();
void InitGame();
void SpawnNewBlock();
BOOL CheckGameOver();
BOOL ProcessStepSlide();
void DrawScene(HDC hdc);
void DrawBoard(HDC hdc);
void DrawUI(HDC hdc);
void HandleMenu(HWND hWnd, int menuId);
void HandleLButtonDown(HWND hWnd, int x, int y);
void HandleLButtonUp(HWND hWnd, int x, int y);
void OnTimer(HWND hWnd, UINT_PTR id);

// 초기화
void CreateAllMemDC(HDC hDC) {
    for (int i = 0; i < TOTAL_DC_COUNT; i++) g_hMemDC[i] = CreateCompatibleDC(hDC);

    g_hBmp[IDC_BACKBUFFER] = CreateCompatibleBitmap(hDC, 1200, 900);
    g_hOldBmp[IDC_BACKBUFFER] = (HBITMAP)SelectObject(g_hMemDC[IDC_BACKBUFFER], g_hBmp[IDC_BACKBUFFER]);

    g_hBmp[IDC_BG] = (HBITMAP)LoadImage(NULL, L"bg.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_OBSTACLE] = (HBITMAP)LoadImage(NULL, L"obstacle.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_BLK_2] = (HBITMAP)LoadImage(NULL, L"block_2.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_BLK_4] = (HBITMAP)LoadImage(NULL, L"block_4.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_BLK_8] = (HBITMAP)LoadImage(NULL, L"block_8.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_BLK_16] = (HBITMAP)LoadImage(NULL, L"block_16.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_BLK_32] = (HBITMAP)LoadImage(NULL, L"block_32.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);
    g_hBmp[IDC_BLK_64] = (HBITMAP)LoadImage(NULL, L"block_64.bmp", IMAGE_BITMAP, BITMAP_SIZE, BITMAP_SIZE, LR_LOADFROMFILE);

    for (int i = 1; i < TOTAL_DC_COUNT; i++) {
        if (g_hBmp[i]) g_hOldBmp[i] = (HBITMAP)SelectObject(g_hMemDC[i], g_hBmp[i]);
    }
}

void DestroyAllMemDC() {
    for (int i = 0; i < TOTAL_DC_COUNT; i++) {
        if (g_hMemDC[i]) {
            SelectObject(g_hMemDC[i], g_hOldBmp[i]);
            if (g_hBmp[i]) DeleteObject(g_hBmp[i]);
            DeleteDC(g_hMemDC[i]);
        }
    }
}

void InitGame() {
    srand((unsigned int)time(NULL));
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) g_board[y][x] = BLOCK_EMPTY;
    }

    int obs = 0;
    while (obs < g_obstacleCount) {
        int rx = rand() % BOARD_SIZE, ry = rand() % BOARD_SIZE;
        if (g_board[ry][rx] == BLOCK_EMPTY) { g_board[ry][rx] = BLOCK_OBSTACLE;  obs++; }
    }

    int blk = 0;
    while (blk < 2) {
        int rx = rand() % BOARD_SIZE, ry = rand() % BOARD_SIZE;
        if (g_board[ry][rx] == BLOCK_EMPTY) { g_board[ry][rx] = 2; blk++; }
    }
    g_gameState = STATE_PLAY;
}

void SpawnNewBlock() {
    int empty[BOARD_SIZE * BOARD_SIZE][2], count = 0;

    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            if (g_board[y][x] == BLOCK_EMPTY) { empty[count][0] = x; empty[count][1] = y; count++; }
        }
    }
    if (count > 0) {
        int r = rand() % count;
        g_board[empty[r][1]][empty[r][0]] = 2;
    }
}

// 렌더링
void DrawScene(HDC hDC) {
    RECT rt;
    GetClientRect(g_hWnd, &rt);

    HBRUSH hB = CreateSolidBrush(RGB(250, 248, 239));
    FillRect(g_hMemDC[IDC_BACKBUFFER], &rt, hB);
    DeleteObject(hB);

    DrawBoard(g_hMemDC[IDC_BACKBUFFER]);
    DrawUI(g_hMemDC[IDC_BACKBUFFER]);

    BitBlt(hDC, 0, 0, rt.right, rt.bottom, g_hMemDC[IDC_BACKBUFFER], 0, 0, SRCCOPY);
}

void DrawBoard(HDC hDC) {
    HBRUSH hBoardB = CreateSolidBrush(RGB(187, 173, 160));
    RECT rBoard = { g_boardStartX - 5, g_boardStartY - 5, g_boardStartX + (g_cellSize * BOARD_SIZE) + 5, g_boardStartY + (g_cellSize * BOARD_SIZE) + 5 };
    FillRect(hDC, &rBoard, hBoardB);
    DeleteObject(hBoardB);

    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            int px = g_boardStartX + (x * g_cellSize), py = g_boardStartY + (y * g_cellSize);
            if (g_hBmp[IDC_BG]) StretchBlt(hDC, px + 2, py + 2, g_cellSize - 4, g_cellSize - 4, g_hMemDC[IDC_BG], 0, 0, BITMAP_SIZE, BITMAP_SIZE, SRCCOPY);
            else {
                HBRUSH hEmp = CreateSolidBrush(RGB(205, 193, 180));
                RECT r = { px + 2, py + 2, px + g_cellSize - 2, py + g_cellSize - 2 };
                FillRect(hDC, &r, hEmp);
                DeleteObject(hEmp);
            }

            int v = g_board[y][x];
            if (v == BLOCK_OBSTACLE) {
                if (g_hBmp[IDC_OBSTACLE]) StretchBlt(hDC, px + 2, py + 2, g_cellSize - 4, g_cellSize - 4, g_hMemDC[IDC_OBSTACLE], 0, 0, BITMAP_SIZE, BITMAP_SIZE, SRCCOPY);
            }
            else if (v > 0) {
                int idx = IDC_BLK_2;
                if (v == 4) idx = IDC_BLK_4;
                else if (v == 8) idx = IDC_BLK_8;
                else if (v == 16) idx = IDC_BLK_16;
                else if (v == 32) idx = IDC_BLK_32;
                else if (v == 64) idx = IDC_BLK_64;

                if (g_hBmp[idx]) StretchBlt(hDC, px + 2, py + 2, g_cellSize - 4, g_cellSize - 4, g_hMemDC[idx], 0, 0, BITMAP_SIZE, BITMAP_SIZE, SRCCOPY);
            }
        }
    }
}

void DrawUI(HDC hDC) {
    RECT rt;
    GetClientRect(g_hWnd, &rt);

    RECT rText = { rt.right - 230, g_boardStartY, rt.right - 20, rt.bottom };
    SetTextColor(hDC, RGB(119, 110, 101));
    SetBkMode(hDC, TRANSPARENT);
    HFONT hF = CreateFont(20, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, L"맑은 고딕");
    HFONT hOld = (HFONT)SelectObject(hDC, hF);
    wchar_t buf[512];
    swprintf_s(buf, L"■ 목표 점수: %d\n■ 장애물: %d개\n\n[상태]\n%s", g_targetScore, g_obstacleCount,
        (g_gameState == STATE_START) ? L"게임을 시작하세요." : (g_gameState == STATE_ANIM) ? L"이동 중..." : (g_gameState == STATE_WIN) ? L"★ 승리 ★" : (g_gameState == STATE_LOSE) ? L"패배 (이동 불가)" : L"드래그하여 이동하세요.");
    DrawText(hDC, buf, -1, &rText, DT_LEFT);
    SelectObject(hDC, hOld);
    DeleteObject(hF);
}

// 승리/패배 체크
BOOL CheckGameOver() {
    BOOL hasEmpty = FALSE;
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            if (g_board[y][x] >= g_targetScore) {
                g_gameState = STATE_WIN;
                return TRUE;
            }
            if (g_board[y][x] == BLOCK_EMPTY) hasEmpty = TRUE;
        }
    }
    if (hasEmpty) return FALSE;

    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            if (g_board[y][x] == BLOCK_OBSTACLE) continue;
            if (x + 1 < BOARD_SIZE && g_board[y][x + 1] == g_board[y][x]) return FALSE;
            if (y + 1 < BOARD_SIZE && g_board[y + 1][x] == g_board[y][x]) return FALSE;
        }
    }
    g_gameState = STATE_LOSE;
    return TRUE;
}

// 한 단계(한 칸)만 이동시키는 핵심 애니메이션 로직
BOOL ProcessStepSlide() {
    BOOL moved = FALSE;
    switch (g_animDirection) {
    case DIR_RIGHT:
        for (int y = 0; y < BOARD_SIZE; y++) {
            for (int x = BOARD_SIZE - 2; x >= 0; x--) {
                if (g_board[y][x] > 0) {
                    if (g_board[y][x + 1] == BLOCK_EMPTY) {
                        g_board[y][x + 1] = g_board[y][x];
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y][x + 1] = g_hasMergedThisTurn[y][x];
                        g_hasMergedThisTurn[y][x] = FALSE;
                        moved = TRUE;
                    }
                    else if (g_board[y][x + 1] == g_board[y][x] && !g_hasMergedThisTurn[y][x + 1] && !g_hasMergedThisTurn[y][x]) {
                        g_board[y][x + 1] *= 2;
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y][x + 1] = TRUE;
                        moved = TRUE;
                    }
                }
            }
        }
        break;
    case DIR_LEFT:
        for (int y = 0; y < BOARD_SIZE; y++) {
            for (int x = 1; x < BOARD_SIZE; x++) {
                if (g_board[y][x] > 0) {
                    if (g_board[y][x - 1] == BLOCK_EMPTY) {
                        g_board[y][x - 1] = g_board[y][x];
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y][x - 1] = g_hasMergedThisTurn[y][x];
                        g_hasMergedThisTurn[y][x] = FALSE;
                        moved = TRUE;
                    }
                    else if (g_board[y][x - 1] == g_board[y][x] && !g_hasMergedThisTurn[y][x - 1] && !g_hasMergedThisTurn[y][x]) {
                        g_board[y][x - 1] *= 2;
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y][x - 1] = TRUE;
                        moved = TRUE;
                    }
                }
            }
        }
        break;
    case DIR_DOWN:
        for (int x = 0; x < BOARD_SIZE; x++) {
            for (int y = BOARD_SIZE - 2; y >= 0; y--) {
                if (g_board[y][x] > 0) {
                    if (g_board[y + 1][x] == BLOCK_EMPTY) {
                        g_board[y + 1][x] = g_board[y][x];
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y + 1][x] = g_hasMergedThisTurn[y][x];
                        g_hasMergedThisTurn[y][x] = FALSE;
                        moved = TRUE;
                    }
                    else if (g_board[y + 1][x] == g_board[y][x] && !g_hasMergedThisTurn[y + 1][x] && !g_hasMergedThisTurn[y][x]) {
                        g_board[y + 1][x] *= 2;
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y + 1][x] = TRUE;
                        moved = TRUE;
                    }
                }
            }
        }
        break;
    case DIR_UP:
        for (int x = 0; x < BOARD_SIZE; x++) {
            for (int y = 1; y < BOARD_SIZE; y++) {
                if (g_board[y][x] > 0) {
                    if (g_board[y - 1][x] == BLOCK_EMPTY) {
                        g_board[y - 1][x] = g_board[y][x];
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y - 1][x] = g_hasMergedThisTurn[y][x];
                        g_hasMergedThisTurn[y][x] = FALSE;
                        moved = TRUE;
                    }
                    else if (g_board[y - 1][x] == g_board[y][x] && !g_hasMergedThisTurn[y - 1][x] && !g_hasMergedThisTurn[y][x]) {
                        g_board[y - 1][x] *= 2;
                        g_board[y][x] = BLOCK_EMPTY;

                        g_hasMergedThisTurn[y - 1][x] = TRUE;
                        moved = TRUE;
                    }
                }
            }
        }
        break;
    }
    if (moved) g_overallMoved = TRUE;
    return moved;
}

// 메뉴
void HandleMenu(HWND hWnd, int menuId) {
    switch (menuId) {
    case ID_GAME_START: InitGame(); break;
    case ID_GAME_EXIT: DestroyWindow(hWnd); break;
    case ID_SCORE_32: g_targetScore = 32; InitGame(); break;
    case ID_SCORE_64: g_targetScore = 64; InitGame(); break;
    case ID_OBSTACLE_2: g_obstacleCount = 2; InitGame(); break;
    case ID_OBSTACLE_3: g_obstacleCount = 3; InitGame(); break;
    case ID_OBSTACLE_4: g_obstacleCount = 4; InitGame(); break;
    }
    InvalidateRect(hWnd, NULL, FALSE);
}

// 마우스 입력
void HandleLButtonDown(HWND hWnd, int x, int y) {
    if (g_gameState != STATE_PLAY) return;

    g_ptStart.x = x; g_ptStart.y = y; g_isDragging = TRUE;
}

void HandleLButtonUp(HWND hWnd, int x, int y) {
    if (!g_isDragging || g_gameState != STATE_PLAY) return;

    g_isDragging = FALSE;

    int dx = x - g_ptStart.x, dy = y - g_ptStart.y;

    if (abs(dx) < 30 && abs(dy) < 30) return;

    if (abs(dx) > abs(dy)) g_animDirection = (dx > 0) ? DIR_RIGHT : DIR_LEFT;
    else g_animDirection = (dy > 0) ? DIR_DOWN : DIR_UP;

    g_overallMoved = FALSE;

    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) g_hasMergedThisTurn[y][x] = FALSE;
    }
    g_gameState = STATE_ANIM;
    SetTimer(hWnd, TIMER_ANIM, ANIM_SPEED, NULL);
}

void OnTimer(HWND hWnd, UINT_PTR id) {
    if (id == TIMER_ANIM) {
        if (!ProcessStepSlide()) {
            KillTimer(hWnd, TIMER_ANIM);
            g_gameState = STATE_PLAY;

            if (g_overallMoved) SpawnNewBlock();
            CheckGameOver();
        }
        InvalidateRect(hWnd, NULL, FALSE);
    }
}

LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"windows program 1";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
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
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 1024, 768, NULL, LoadMenu(g_hInst, MAKEINTRESOURCE(IDR_MENU1)), hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }
    return Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    PAINTSTRUCT ps;
    HDC hDC;

    switch (msg) {
    case WM_CREATE:
        g_hWnd = hWnd;
        hDC = GetDC(hWnd);
        CreateAllMemDC(hDC);
        ReleaseDC(hWnd, hDC);
        break;

    case WM_SIZE: {
        int winW = LOWORD(lParam), winH = HIWORD(lParam);

        if (winW == 0 || winH == 0) return 0;

        hDC = GetDC(hWnd);
        if (g_hBmp[IDC_BACKBUFFER]) {
            SelectObject(g_hMemDC[IDC_BACKBUFFER], g_hOldBmp[IDC_BACKBUFFER]);
            DeleteObject(g_hBmp[IDC_BACKBUFFER]);
        }
        g_hBmp[IDC_BACKBUFFER] = CreateCompatibleBitmap(hDC, winW, winH);
        g_hOldBmp[IDC_BACKBUFFER] = (HBITMAP)SelectObject(g_hMemDC[IDC_BACKBUFFER], g_hBmp[IDC_BACKBUFFER]);
        ReleaseDC(hWnd, hDC);

        int minE = (winW - 300 < winH - 100) ? winW - 300 : winH - 100;
        g_cellSize = (minE < 120) ? 20 : minE / BOARD_SIZE;
        g_boardStartX = 50; g_boardStartY = (winH - (g_cellSize * BOARD_SIZE)) / 2;

        InvalidateRect(hWnd, NULL, FALSE);
        break;
    }

    case WM_LBUTTONDOWN:
        HandleLButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_LBUTTONUP:
        HandleLButtonUp(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_TIMER:
        OnTimer(hWnd, (UINT_PTR)wParam);
        break;

    case WM_COMMAND:
        HandleMenu(hWnd, LOWORD(wParam));
        break;

    case WM_PAINT:
        hDC = BeginPaint(hWnd, &ps);
        DrawScene(hDC); 
        EndPaint(hWnd, &ps);
        break;

    case WM_DESTROY:
        DestroyAllMemDC();
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}