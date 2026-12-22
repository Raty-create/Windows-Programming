#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>
#include "resource.h"

#define BRICK_COLS 10
#define BRICK_ROWS 3

#define TIMER_GAME 1
#define TIMER_BRICK_SLIDE 2
#define TIMER_FALL 3
#define TIMER_GAME_TIME 4

#define BRICK_AREA_TOP 40
#define BRICK_AREA_MARGIN 60
#define BRICKS_GAP_MARGIN 3

#define BALL_DIAMETER 15

#define BALL_MOVE_TIME 16
#define BRICK_SLIDE_MOVE_TIME 30
#define BRICK_FALL_TIME 15
#define GAME_PRINT_TIME 1000

int WndWidth, WndHeight;

typedef enum {
	STATE_READY, STATE_PLAY, STATE_PAUSE
} GamePhase;

GamePhase phase;

typedef struct {
	float x, y;
	int width, height;
	BOOL alive;
	COLORREF color;
	float fallY;
	BOOL falling;
} Brick;

Brick bricks[BRICK_ROWS][BRICK_COLS];
float brickSlideX = 0.0f;
float brickSlideDir = 1.0f;
int colorChangedCount = 0;
int destroyedCount = 0;

typedef struct {
	float x, y;
	int width, height;
	BOOL isDragging;
	int dragOffsetX;
} Bar;

Bar bar;

typedef struct {
	float x, y;
	float dx, dy;
	BOOL active;
} Ball;

Ball ball;

TCHAR timeStr[256] = L"";
SYSTEMTIME gameStartTime;
SYSTEMTIME currentTime;

DWORD startTime;
DWORD totalPausedTime;
DWORD pauseStartTime;

BOOL pressT = FALSE;

// 초기 설정
void InitBricks() {
	int startX = BRICK_AREA_MARGIN;
	int startY = BRICK_AREA_TOP;
	int oneBrickWidth = (WndWidth - BRICK_AREA_MARGIN * 2) / BRICK_COLS;
	int oneBrickHeight = WndHeight / 20;

	for (int r = 0; r < BRICK_ROWS; r++) {
		for (int c = 0; c < BRICK_COLS; c++) {
			bricks[r][c].x = startX + c * oneBrickWidth;
			bricks[r][c].y = startY + r * oneBrickHeight;
			bricks[r][c].width = oneBrickWidth - BRICKS_GAP_MARGIN;
			bricks[r][c].height = oneBrickHeight - BRICKS_GAP_MARGIN;
			bricks[r][c].alive = TRUE;
			bricks[r][c].falling = FALSE;
			bricks[r][c].fallY = 0.0f;
			bricks[r][c].color = RGB(176, 51, 26);
		}
	}
}

void InitBar() {
	bar.width = WndWidth / 5;
	bar.height = WndHeight / 16;
	bar.x = (WndWidth - bar.width) / 2.0f;
	bar.y = WndHeight - bar.height;
}

void InitBall() {
	ball.x = bar.x + bar.width / 2.0f;
	ball.y = bar.y - BALL_DIAMETER - 2;
	ball.dx = 7.0f;
	ball.dy = 7.0f;
	ball.active = FALSE;
}

void InitGame() {
	phase = STATE_READY;
	brickSlideX = 0.0f;
	brickSlideDir = 1.0f;
	colorChangedCount = 0;
	destroyedCount = 0;
	startTime = 0;
	totalPausedTime = 0;
	pauseStartTime = 0;
	timeStr[0] = L'\0';
	pressT = FALSE;

	InitBricks();
	InitBar();
	InitBall();
}

// 그리기
void DrawBricks(HDC mDC) {
	HPEN hPen = CreatePen(PS_SOLID, 1, RGB(255,255,255));
	HPEN oldPen = (HPEN)SelectObject(mDC, hPen);

	for (int r = 0; r < BRICK_ROWS; r++) {
		for (int c = 0; c < BRICK_COLS; c++) {
			if (!bricks[r][c].alive) continue;
			
			SelectObject(mDC, GetStockObject(DC_BRUSH));
			SetDCBrushColor(mDC, bricks[r][c].color);

			Rectangle(mDC, bricks[r][c].x + brickSlideX, bricks[r][c].y + bricks[r][c].fallY, bricks[r][c].x + brickSlideX + bricks[r][c].width, bricks[r][c].y + bricks[r][c].fallY + bricks[r][c].height);
		}
	}

	SelectObject(mDC, oldPen);
	DeleteObject(hPen);
}

void DrawBar(HDC mDC) {
	SelectObject(mDC, GetStockObject(DC_BRUSH));
	SetDCBrushColor(mDC, RGB(140, 242, 191));

	RoundRect(mDC, bar.x, bar.y, bar.x + bar.width, bar.y + bar.height - 5, 24, 24);
}

void DrawBall(HDC mDC) {
	HPEN hP = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
	HPEN oldP = (HPEN)SelectObject(mDC, hP);
	SelectObject(mDC, GetStockObject(WHITE_BRUSH));

	Ellipse(mDC, ball.x - BALL_DIAMETER, ball.y - BALL_DIAMETER, ball.x + BALL_DIAMETER, ball.y + BALL_DIAMETER);

	SelectObject(mDC, oldP);
	DeleteObject(hP);
}

void DrawStats(HDC mDC) {
	TCHAR buf[128];

	SetTextColor(mDC, RGB(255, 255, 255));
	SetBkMode(mDC, TRANSPARENT);

	HFONT hFont = CreateFont(40, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Gabriola");
	HFONT oldFont = (HFONT)SelectObject(mDC, hFont);

	wsprintf(buf, L"Bricks Count Changed Color: %d", colorChangedCount);
	TextOut(mDC, WndWidth / 2 - lstrlen(buf) * 4, WndHeight / 2 - lstrlen(buf), buf, lstrlen(buf));

	wsprintf(buf, L"Destroyed Bricks Count: %d", destroyedCount);
	TextOut(mDC, WndWidth / 2 - lstrlen(buf) * 4, WndHeight / 2 + 10, buf, lstrlen(buf));

	SelectObject(mDC, oldFont);
	DeleteObject(hFont);
}

void DrawTime(HDC mDC) {
	SetTextColor(mDC, RGB(255, 255, 255));
	SetBkMode(mDC, TRANSPARENT);

	HFONT hFont = CreateFont(16, 6, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Segoe Script");
	HFONT oldFont = (HFONT)SelectObject(mDC, hFont);

	TextOut(mDC, 0, 0, timeStr, lstrlen(timeStr));

	SelectObject(mDC, oldFont);
	DeleteObject(hFont);
}

// 게임 업데이트
void CheckWallCollision() {
	if (ball.x - BALL_DIAMETER <= 0) {
		ball.x = BALL_DIAMETER;
		ball.dx = -ball.dx;
	}
	if (ball.x + BALL_DIAMETER >= WndWidth) {
		ball.x = WndWidth - BALL_DIAMETER;
		ball.dx = -ball.dx;
	}
	if (ball.y - BALL_DIAMETER <= 0) {
		ball.y = BALL_DIAMETER;
		ball.dy = -ball.dy;
	}
}

void CheckBarCollision() {
	if (ball.y + BALL_DIAMETER >= bar.y && ball.x >= bar.x && ball.x <= bar.x + bar.width) {
		ball.dy = -fabsf(ball.dy);

		float offset = (ball.x - (bar.x + bar.width / 2.0f)) / (bar.width / 2.0f);
        ball.dx = offset * 15.0f;
	}
}

void ChangeRowColor(int idx) {
	COLORREF newCr = RGB(rand() % 256, rand() % 256, rand() % 256);
	for (int c = 0; c < BRICK_COLS; c++)
		bricks[idx][c].color = newCr;
}

void CheckBrickCollision() {
	for (int r = 0; r < BRICK_ROWS; r++) {
		for (int c = 0; c < BRICK_COLS; c++) {
			if (!bricks[r][c].alive || bricks[r][c].falling) continue;

			float bx = bricks[r][c].x + brickSlideX;
			float by = bricks[r][c].y;
			float bw = bricks[r][c].width;
			float bh = bricks[r][c].height;

			if (ball.x + BALL_DIAMETER >= bx && ball.x - BALL_DIAMETER <= bx + bw && ball.y + BALL_DIAMETER >= by && ball.y - BALL_DIAMETER <= by + bh) {
				ChangeRowColor(r);
				bricks[r][c].falling = TRUE;

				for (int i = 0; i < BRICK_COLS; i++) {
					if (bricks[r][i].alive)
						colorChangedCount++;
				}

				ball.dy = -ball.dy;
				return;
			}
		}
	}
}

void CheckBallLost() {
	if (ball.y - BALL_DIAMETER > WndHeight) {
		ball.x = bar.x + bar.width / 2.0f;
		ball.y = bar.y - BALL_DIAMETER - 2;
	}
}

void UpdateBall() {
	if (!ball.active) {
		ball.x = bar.x + bar.width / 2.0f;
		ball.y = bar.y - BALL_DIAMETER - 2;
		return;
	}

	ball.x += ball.dx;
	ball.y += ball.dy;

	CheckWallCollision();
	CheckBarCollision();
	CheckBrickCollision();
	CheckBallLost();
}

// 벽돌
void UpdateBrickSlide() {
	brickSlideX += brickSlideDir * 2.0f;

	if (brickSlideX > BRICK_AREA_MARGIN) {
		brickSlideX = BRICK_AREA_MARGIN;
		brickSlideDir = -1.0f;
	}
	if (brickSlideX < -BRICK_AREA_MARGIN) {
		brickSlideX = -BRICK_AREA_MARGIN;
		brickSlideDir = 1.0f;
	}
}

void UpdateFallingBricks() {
	for (int r = 0; r < BRICK_ROWS; r++) {
		for (int c = 0; c < BRICK_COLS; c++) {
			if (!bricks[r][c].falling) continue;

			bricks[r][c].fallY += 8.0f;
			bricks[r][c].color = RGB(rand() % 256, rand() % 256, rand() % 256);
			if (bricks[r][c].y + bricks[r][c].fallY > WndHeight) {
				bricks[r][c].alive = FALSE;
				bricks[r][c].falling = FALSE;
				destroyedCount++;
			}
		}
	}
}

// 메뉴/키보드
void OnStart(HWND hWnd) {
	if (phase == STATE_READY) {
		phase = STATE_PLAY;
		ball.active = TRUE;
		GetLocalTime(&gameStartTime);
		startTime = GetTickCount64();
		SetTimer(hWnd, TIMER_GAME, BALL_MOVE_TIME, NULL);
		SetTimer(hWnd, TIMER_BRICK_SLIDE, BRICK_SLIDE_MOVE_TIME, NULL);
		SetTimer(hWnd, TIMER_FALL, BRICK_FALL_TIME, NULL);
	}
}

void OnPause(HWND hWnd) {
	if (phase == STATE_PLAY) {
		phase = STATE_PAUSE;
		
		KillTimer(hWnd, TIMER_GAME);
		KillTimer(hWnd, TIMER_BRICK_SLIDE);
		KillTimer(hWnd, TIMER_FALL);
		KillTimer(hWnd, TIMER_GAME_TIME);
		
		pauseStartTime = GetTickCount64();

		InvalidateRect(hWnd, NULL, FALSE);
	}
}

void OnReStart(HWND hWnd) {
	if (phase == STATE_PAUSE) {
		phase = STATE_PLAY;
		
		SetTimer(hWnd, TIMER_GAME, BALL_MOVE_TIME, NULL);
		SetTimer(hWnd, TIMER_BRICK_SLIDE, BRICK_SLIDE_MOVE_TIME, NULL);
		SetTimer(hWnd, TIMER_FALL, BRICK_FALL_TIME, NULL);
		SetTimer(hWnd, TIMER_GAME_TIME, GAME_PRINT_TIME, NULL);

		totalPausedTime += GetTickCount64() - pauseStartTime;
	}
}

void OnTime(HWND hWnd) {
	SetTimer(hWnd, TIMER_GAME_TIME, GAME_PRINT_TIME, NULL);

	GetLocalTime(&currentTime);

	DWORD playingTime = (GetTickCount64() - startTime - totalPausedTime) / 1000;

	wsprintf(timeStr, L"Start: %02d:%02d:%02d    Now: %02d:%02d:%02d    Playing: %dsec",
		gameStartTime.wHour, gameStartTime.wMinute, gameStartTime.wSecond,
		currentTime.wHour, currentTime.wMinute, currentTime.wSecond,
		playingTime);
}

void OnSpeedUp() {
	ball.dx = (ball.dx > 0) ? fminf(ball.dx + 1.0f, 15.0f) : fmaxf(ball.dx - 1.0f, -15.0f);
	ball.dy = (ball.dy > 0) ? fminf(ball.dy + 1.0f, 15.0f) : fmaxf(ball.dy - 1.0f, -15.0f);
}

void OnSpeedDown() {
	ball.dx = (ball.dx > 0) ? fmaxf(ball.dx - 1.0f, 7.0f) : fminf(ball.dx + 1.0f, -7.0f);
	ball.dy = (ball.dy > 0) ? fmaxf(ball.dy - 1.0f, 7.0f) : fminf(ball.dy + 1.0f, -7.0f);
}

void OnReset(HWND hWnd) {
	KillTimer(hWnd, TIMER_GAME);
	KillTimer(hWnd, TIMER_BRICK_SLIDE);
	KillTimer(hWnd, TIMER_FALL);
	KillTimer(hWnd, TIMER_GAME_TIME);

	InitGame();
}

HINSTANCE g_hInst;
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
	WndClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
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


LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	PAINTSTRUCT ps;
	HDC hDC, mDC;
	HBITMAP hBitmap, oldBitMap;

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	static int mx, my;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		break;
	case WM_SIZE:
		InitGame();
		break;
	case WM_TIMER:
		if (wParam == TIMER_GAME && phase == STATE_PLAY)
			UpdateBall();
		if (wParam == TIMER_BRICK_SLIDE && phase == STATE_PLAY)
			UpdateBrickSlide();
		if (wParam == TIMER_FALL)
			UpdateFallingBricks();
		if (wParam == TIMER_GAME_TIME && pressT)
			OnTime(hWnd);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONDOWN:
		mx = LOWORD(lParam);
		my = HIWORD(lParam);

		if (mx >= bar.x && mx <= bar.x + bar.width && my >= bar.y && my <= bar.y + bar.height) {
			bar.isDragging = TRUE;
			bar.dragOffsetX = mx - bar.x;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_MOUSEMOVE:
		mx = LOWORD(lParam);

		if (bar.isDragging) {
			bar.x = mx - bar.dragOffsetX;

			if (bar.x < 0) bar.x = 0;
			if (bar.x + bar.width > WndWidth) bar.x = WndWidth - bar.width;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONUP:
		bar.isDragging = FALSE;

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam == 's' || wParam == 'S')
			OnStart(hWnd);
		else if (wParam == 'p' || wParam == 'P') {
			if (phase == STATE_PLAY) OnPause(hWnd);
			else if (phase == STATE_PAUSE) OnReStart(hWnd);
		}
		else if (wParam == 't' || wParam == 'T') {
			if (phase != STATE_READY)
				pressT = !pressT;
			if (phase == STATE_PAUSE) pressT = FALSE;
			if (pressT) OnTime(hWnd);
			else timeStr[0] = L'\0';
		}
		else if (wParam == '=')
			OnSpeedUp();
		else if (wParam == '-')
			OnSpeedDown();
		else if (wParam == 'r' || wParam == 'R')
			OnReset(hWnd);
		else if (wParam == 'q' || wParam == 'Q')
			DestroyWindow(hWnd);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_COMMAND:
		switch (wParam) {
		case ID_MENU_START:
			OnStart(hWnd);
			break;
		case ID_MENU_PAUSE:
			OnPause(hWnd);
			break;
		case ID_MENU_RESTART:
			OnReStart(hWnd);
			break;
		case ID_MENU_TIME:
			if (phase != STATE_READY)
				pressT = !pressT;
			if (phase == STATE_PAUSE) pressT = FALSE;
			if (pressT) OnTime(hWnd);
			else timeStr[0] = L'\0';
			break;
		case ID_MENU_SPEEDUP:
			OnSpeedUp();
			break;
		case ID_MENU_SPEEDDOWN:
			OnSpeedDown();
			break;
		case ID_MENU_RESET:
			OnReset(hWnd);
			break;
		case ID_MENU_QUIT:
			DestroyWindow(hWnd);
			break;
		}
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		oldBitMap = (HBITMAP)SelectObject(mDC, hBitmap);
		FillRect(mDC, &rt, (HBRUSH)GetStockObject(BLACK_BRUSH));

		DrawBricks(mDC);
		DrawBar(mDC);
		DrawBall(mDC);
		if (phase == STATE_PAUSE) DrawStats(mDC);
		if (pressT) DrawTime(mDC);

		BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldBitMap);
		DeleteObject(hBitmap);
		DeleteDC(mDC);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		KillTimer(hWnd, TIMER_GAME);
		KillTimer(hWnd, TIMER_BRICK_SLIDE);
		KillTimer(hWnd, TIMER_FALL);
		KillTimer(hWnd, TIMER_GAME_TIME);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}