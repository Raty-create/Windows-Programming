#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#pragma comment(lib, "msimg32.lib")

// 타이머 ID 정의
#define TIMER_UPDATE 1

// 전역 변수 및 게임 상태 정의
const int WIN_WIDTH = 800;
const int WIN_HEIGHT = 600;
int TimerFrame = 30;

// 고양이 상태
POINT g_catPos;
double g_catSpeed = 5.0;
double g_catDirX = 1.0;
double g_catDirY = 0.0;
int g_catAnimState = 0; // 0: 일반 이동, 1: 마우스 클릭 시 특별 애니메이션
int g_catFrame = 0;
int g_specialAnimCount = 0; // 특별 애니메이션 유지 프레임 수

// 쥐 상태
BOOL g_isMouseActive = FALSE;
POINT g_mousePos;
int g_mouseFrame = 0;

// 먹이 상태
BOOL g_isFoodActive = FALSE;
POINT g_foodPos;

// 배경 이미지
HBITMAP g_hBgBmp;
int g_bgW;
int g_bgH;

// 고양이 BMP 관련 변수
HBITMAP g_hCatBmp;          // 비트맵 핸들
int g_catW;         // 한 프레임 너비
int g_catH;        // 한 프레임 높이

HBITMAP g_hCatClickBmp;
int g_catClickW;
int g_catClickH;

// 쥐 BMP 관련 변수
HBITMAP g_hMouseBmp;
int g_mouseW;
int g_mouseH;

// 함수 선언
void LoadBgImage();
void LoadFirstCatImages();
void LoadMouseImages();
void ResetGame();
void UpdateGame(HWND hWnd);
void DrawGame(HWND hWnd, HDC hdc);
void DrawCatAnim(HDC hDC);
void DrawMouseAnim(HDC hDC);
void HandleKey(HWND hWnd, int key);
void HandleLButtonDown(HWND hWnd, int x, int y);
void HandleMouseMove(int x, int y);
void HandleLButtonUp();
void HandleRButtonDown(int x, int y);

// 이미지 로드
void LoadBgImage() {
    g_hBgBmp = (HBITMAP)LoadImage(NULL, L"background_garden.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBgBmp) {
        BITMAP bgBmp;
        GetObject(g_hBgBmp, sizeof(BITMAP), &bgBmp);

        g_bgW = bgBmp.bmWidth;
        g_bgH = bgBmp.bmHeight;
    }
}

void LoadFirstCatImages() {
    g_hCatBmp = (HBITMAP)LoadImage(NULL, L"cat_walk_4.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hCatBmp) {
        BITMAP cBmp;
        GetObject(g_hCatBmp, sizeof(BITMAP), &cBmp);

        g_catW = cBmp.bmWidth / 8;
        g_catH = cBmp.bmHeight;
    }
}

void LoadClickCatImages() {
    g_hCatClickBmp = (HBITMAP)LoadImage(NULL, L"cat_click.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hCatClickBmp) {
        BITMAP cCBmp;
        GetObject(g_hCatClickBmp, sizeof(BITMAP), &cCBmp);

        g_catClickW = cCBmp.bmWidth / 8;
        g_catClickH = cCBmp.bmHeight;
    }
}

void LoadMouseImages() {
    g_hMouseBmp = (HBITMAP)LoadImage(NULL, L"mouse_walk.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hMouseBmp) {
        BITMAP mBmp;
        GetObject(g_hMouseBmp, sizeof(BITMAP), &mBmp);

        g_mouseW = mBmp.bmWidth / 8;
        g_mouseH = mBmp.bmHeight;
    }
}

void DrawCatAnim(HDC hDC) {
    if (g_hCatBmp) {
        // 현재 프레임에 맞춰 잘라올 원본 가로 좌표(srcX)를 정확히 계산
        int srcX = g_catFrame * g_catW;
        int srcY = 0;

        // 화면에 고양이가 그려질 중심점 사각형 좌표
        int destX = g_catPos.x - (g_catW / 2);
        int destY = g_catPos.y - (g_catH / 2);

        // 임시 비트맵 DC 생성
        HDC hCatDC = CreateCompatibleDC(hDC);
        HBITMAP hOldCatBmp = (HBITMAP)SelectObject(hCatDC, g_hCatBmp);

        TransparentBlt(hDC, destX, destY, g_catW, g_catH, hCatDC, srcX, srcY, g_catW, g_catH, RGB(255, 255, 255));

        // 자원 반환
        SelectObject(hCatDC, hOldCatBmp);
        DeleteDC(hCatDC);
    }
}

void DrawCatClickAnim(HDC hDC) {
    if (g_hCatClickBmp) {
        int srcX = g_catFrame * g_catClickW;
        int srcY = 0;

        int destX = g_catPos.x - (g_catClickW / 2);
        int destY = g_catPos.y - (g_catClickH / 2);

        HDC hCatClickDC = CreateCompatibleDC(hDC);
        HBITMAP hOldCatClickBmp = (HBITMAP)SelectObject(hCatClickDC, g_hCatClickBmp);

        TransparentBlt(hDC, destX, destY, g_catClickW, g_catClickH, hCatClickDC, srcX, srcY, g_catClickW, g_catClickH, RGB(255, 255, 255));

        SelectObject(hCatClickDC, hOldCatClickBmp);
        DeleteDC(hCatClickDC);
    }
}

void DrawMouseAnim(HDC hDC) {
    if (g_hMouseBmp) {
        int srcX = g_mouseFrame * g_mouseW;
        int srcY = 0;

        int destX = g_mousePos.x - (g_mouseW / 2);
        int destY = g_mousePos.y - (g_mouseH / 2);

        HDC hMouseDC = CreateCompatibleDC(hDC);
        HBITMAP hOldMouseBmp = (HBITMAP)SelectObject(hMouseDC, g_hMouseBmp);

        TransparentBlt(hDC, destX, destY, g_mouseW, g_mouseH, hMouseDC, srcX, srcY, g_mouseW, g_mouseH, RGB(255, 255, 255));

        SelectObject(hMouseDC, hOldMouseBmp);
        DeleteDC(hMouseDC);
    }
}

// 초기화 또는 리셋 함수
void ResetGame() {
    g_catPos.x = WIN_WIDTH / 2;
    g_catPos.y = WIN_HEIGHT / 2;
    g_catSpeed = 5.0;

    // 최초 무작위 방향 벡터 설정
    double angle = (rand() % 360) * 3.141592 / 180.0;
    g_catDirX = cos(angle);
    g_catDirY = sin(angle);

    g_catAnimState = 0;
    g_catFrame = 0;
    g_specialAnimCount = 0;

    g_isMouseActive = FALSE;
    g_isFoodActive = FALSE;
}

// 게임 로직 업데이트 처리 함수
void UpdateGame(HWND hWnd) {
    // 프레임 인덱스 카운트 (애니메이션 효과)
    g_catFrame = (g_catFrame + 1) % 8;
    if (g_isMouseActive) {
        g_mouseFrame = (g_mouseFrame + 1) % 8;
    }

    // 특별 애니메이션 상태 카운트 다운
    if (g_catAnimState == 1) {
        LoadClickCatImages();
        g_specialAnimCount--;
        if (g_specialAnimCount <= 0) {
            KillTimer(hWnd, TIMER_UPDATE);
            TimerFrame = 30;
            SetTimer(hWnd, TIMER_UPDATE, TimerFrame, NULL);
            g_catAnimState = 0; // 원래 애니메이션으로 복귀
        }
    }

    // 고양이의 타겟 추적 알고리즘 우선순위
    // 1순위: 쥐가 존재하면 쥐 방향으로 이동
    if (g_isMouseActive) {
        double dx = g_mousePos.x - g_catPos.x;
        double dy = g_mousePos.y - g_catPos.y;
        double dist = sqrt(dx * dx + dy * dy);
        if (dist > 5.0) {
            g_catDirX = dx / dist;
            g_catDirY = dy / dist;
            g_catPos.x += (int)(g_catDirX * g_catSpeed);
            g_catPos.y += (int)(g_catDirY * g_catSpeed);
        }
    }
    // 2순위: 먹이가 존재하면 먹이 방향으로 이동
    else if (g_isFoodActive) {
        double dx = g_foodPos.x - g_catPos.x;
        double dy = g_foodPos.y - g_catPos.y;
        double dist = sqrt(dx * dx + dy * dy);
        if (dist > 5.0) {
            g_catDirX = dx / dist;
            g_catDirY = dy / dist;
            g_catPos.x += (int)(g_catDirX * g_catSpeed);
            g_catPos.y += (int)(g_catDirY * g_catSpeed);

            // 먹이에 도달하여 먹었을 때의 충돌 판정 (거리 20 미만)
            if (dist < 100.0) {
                g_isFoodActive = FALSE;
                g_catSpeed += 1.5;
            }
        }
    }
    // 3순위: 아무것도 없으면 원래 설정된 랜덤한 방향으로 자동 이동 및 벽 튕기기
    else {
        g_catPos.x += (int)(g_catDirX * g_catSpeed);
        g_catPos.y += (int)(g_catDirY * g_catSpeed);

        // 화면 경계 충돌 처리 (튕기기 효과)
        if (g_catPos.x - g_catW / 2 < 0 || g_catPos.x + g_catW / 2 > WIN_WIDTH) {
            g_catDirX = -g_catDirX;
            g_catPos.x += (int)(g_catDirX * g_catSpeed);
        }
        if (g_catPos.y - g_catH / 2 < 0 || g_catPos.y + g_catH / 2 > WIN_HEIGHT) {
            g_catDirY = -g_catDirY;
            g_catPos.y += (int)(g_catDirY * g_catSpeed);
        }
    }
}

// 화면 렌더링 함수 (더블 버퍼링 적용)
void DrawGame(HWND hWnd, HDC hDC) {
    RECT rect;
    GetClientRect(hWnd, &rect);

    // 메모리 DC 및 호환 비트맵 생성
    HDC hMemDC = CreateCompatibleDC(hDC);
    HBITMAP hMemBitmap = CreateCompatibleBitmap(hDC, rect.right, rect.bottom);
    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hMemBitmap);

    // 배경 이미지 그리기
    if (g_hBgBmp) {
        HDC hBgDC = CreateCompatibleDC(hDC);
        HBITMAP hOldBgBmp = (HBITMAP)SelectObject(hBgDC, g_hBgBmp);

        StretchBlt(hMemDC, 0, 0, rect.right, rect.bottom, hBgDC, 0, 0, g_bgW, g_bgH, SRCCOPY);

        SelectObject(hBgDC, hOldBgBmp);
        DeleteDC(hBgDC);
    }
    else {
        HBRUSH hBGBrush = CreateSolidBrush(RGB(240, 240, 240));
        FillRect(hMemDC, &rect, hBGBrush);
        DeleteObject(hBGBrush);
    }

    // 먹이 그리기 (활성화 상태일 경우 초록색 작은 원)
    if (g_isFoodActive) {
        HBRUSH hFoodBrush = CreateSolidBrush(RGB(34, 177, 76));
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hMemDC, hFoodBrush);
        Ellipse(hMemDC, g_foodPos.x - 10, g_foodPos.y - 10, g_foodPos.x + 10, g_foodPos.y + 10);
        SelectObject(hMemDC, hOldBrush);
        DeleteObject(hFoodBrush);
    }

    // 쥐 애니메이션 그리기
    DrawMouseAnim(hMemDC);

    // 고양이 애니메이션 그리기
    if (g_catAnimState) DrawCatClickAnim(hMemDC);
    else DrawCatAnim(hMemDC);

    // 메모리 버퍼 화면 DC로 복사
    BitBlt(hDC, 0, 0, rect.right, rect.bottom, hMemDC, 0, 0, SRCCOPY);

    // 자원 해제
    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hMemBitmap);
    DeleteDC(hMemDC);
}

// 키보드 입력
void HandleKey(HWND hWnd, int key) {
    switch (key) {
    case VK_OEM_PLUS:
        g_catSpeed += 1.0;
        if (g_catSpeed > 20.0) g_catSpeed = 20.0;
        break;
    case VK_OEM_MINUS:
        g_catSpeed -= 1.0;
        if (g_catSpeed < 1.0) g_catSpeed = 1.0;
        break;
    case 'R':
        ResetGame();
        break;
    case 'Q':
        DestroyWindow(hWnd);
        break;
    }
}

// 마우스 입력
void HandleLButtonDown(HWND hWnd, int x, int y) {
    // 고양이를 클릭했는지 판정 (반지름 40 기준 거리 계산)
    double dx = x - g_catPos.x;
    double dy = y - g_catPos.y;
    if (sqrt(dx * dx + dy * dy) < 100) {
        g_catAnimState = 1;       // 다른 애니메이션 활성화
        g_specialAnimCount = 10;

        KillTimer(hWnd, TIMER_UPDATE);
        TimerFrame = 40;
        SetTimer(hWnd, TIMER_UPDATE, TimerFrame, NULL);

        // 임의의 다른 위치로 순간 이동
        g_catPos.x = rand() % (WIN_WIDTH - 100) + 50;
        g_catPos.y = rand() % (WIN_HEIGHT - 100) + 50;

        // 방향도 새로 설정
        double angle = (rand() % 360) * 3.141592 / 180.0;
        g_catDirX = cos(angle);
        g_catDirY = sin(angle);
    }
    // 고양이를 누르지 않고 배경을 누른 경우 -> 쥐 출현
    else {
        LoadMouseImages();
        g_isMouseActive = TRUE;
        g_mousePos.x = x;
        g_mousePos.y = y;
    }
}

void HandleMouseMove(int x, int y) {
    // 마우스를 클릭하고 드래그하는 중이면 쥐의 위치를 업데이트
    if (g_isMouseActive && (GetKeyState(VK_LBUTTON) < 0)) {
        g_mousePos.x = x;
        g_mousePos.y = y;
    }
}

void HandleLButtonUp() {
    if (!g_isMouseActive) return;

    // 마우스를 놓으면 쥐가 사라짐
    g_isMouseActive = FALSE;
    DeleteObject(g_hMouseBmp);
}

void HandleRButtonDown(int x, int y) {
    // 오른쪽 마우스 버튼으로 배경을 누르면 먹이가 나타남
    g_isFoodActive = TRUE;
    g_foodPos.x = x;
    g_foodPos.y = y;
}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"CatMouseGame";
LPCTSTR lpszWindowName = L"실습 5-5 고양이가 쥐 잡기";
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
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, WIN_WIDTH, WIN_HEIGHT, NULL, NULL, hInstance, NULL);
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
    case WM_CREATE:
        srand((unsigned int)time(NULL));
        LoadBgImage();
        LoadFirstCatImages();
        ResetGame();
        SetTimer(hWnd, TIMER_UPDATE, TimerFrame, NULL);
        break;

    case WM_TIMER:
        if (wParam == TIMER_UPDATE) {
            UpdateGame(hWnd);
            InvalidateRect(hWnd, NULL, FALSE);
        }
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
        HandleRButtonDown(LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_PAINT: {
        hDC = BeginPaint(hWnd, &ps);
        DrawGame(hWnd, hDC);
        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
        if (g_hBgBmp)
            DeleteObject(g_hBgBmp);
        if (g_hCatBmp)
            DeleteObject(g_hCatBmp);
        if (g_hMouseBmp)
            DeleteObject(g_hMouseBmp);
        KillTimer(hWnd, TIMER_UPDATE);
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}