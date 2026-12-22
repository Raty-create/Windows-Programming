#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>

#include "resource.h"

#define PI 3.14159

typedef struct {
	float theta;
	float speed;
	int size;
	int dir;
	COLORREF color;
	BOOL isRect;
	BOOL bgRect;
	BOOL bgTri;
	int cx, cy;
	int originalX, originalY;
	BOOL moved;
} Orbit;

Orbit orbit[4];

int WndWidth, WndHeight, cellSize;

void DrawCir(HDC hDC, int idx, COLORREF color, int size, BOOL crTurn) {
	int cx = orbit[idx].cx;
	int cy = orbit[idx].cy;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(137, 217, 217));
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	if (crTurn)
		SetROP2(hDC, R2_NOTCOPYPEN);

	Ellipse(hDC, cx - s, cy - s, cx + s, cy + s);

	if (crTurn)
		SetROP2(hDC, R2_COPYPEN);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawOrbit(HDC hDC, int idx, COLORREF color, int r, int selected, BOOL crTurn) {
	int cx = orbit[idx].cx;
	int cy = orbit[idx].cy;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(137, 217, 217));
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	if (crTurn)
		SetROP2(hDC, R2_NOTCOPYPEN);

	if (orbit[selected].bgRect)
		Rectangle(hDC, cx - r, cy - r, cx + r, cy + r);
	else if (orbit[selected].bgTri) {
		POINT tri[3] = { {cx, cy - r}, {cx - r, cy + r}, {cx + r, cy + r} };
		Polygon(hDC, tri, 3);
	}
	else
		Ellipse(hDC, cx - r, cy - r, cx + r, cy + r);

	if (crTurn)
		SetROP2(hDC, R2_COPYPEN);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawOrbitCir(HDC hDC, int idx, int size, int selected, BOOL crTurn) {
	int cx = orbit[idx].cx;
	int cy = orbit[idx].cy;

	int r = cellSize / 3;

	int ox = cx + r * cos(orbit[idx].theta);
	int oy = cy + r * sin(orbit[idx].theta);

	int os = size * orbit[idx].size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(137, 217, 217));
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(orbit[idx].color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	if (crTurn)
		SetROP2(hDC, R2_NOTCOPYPEN);

	if (orbit[idx].isRect) {
		if (orbit[selected].bgRect) {
			float ratio = fmod(orbit[idx].theta, 2 * PI) / (2 * PI);

			if (ratio < 0)
				ratio += 1.0f;

			if (ratio < 0.25f) {
				float t = ratio / 0.25f;
				ox = cx + r;
				oy = cy - r + 2 * r * t;
			}
			else if (ratio < 0.5f) {
				float t = (ratio - 0.25f) / 0.25f;
				ox = cx + r - 2 * r * t;
				oy = cy + r;
			}
			else if (ratio < 0.75f) {
				float t = (ratio - 0.5f) / 0.25f;
				ox = cx - r;
				oy = cy + r - 2 * r * t;
			}
			else {
				float t = (ratio - 0.75f) / 0.25f;
				ox = cx - r + 2 * r * t;
				oy = cy - r;
			}

			Rectangle(hDC, ox - os, oy - os, ox + os, oy + os);
		}
		else if (orbit[selected].bgTri) {
			float ratio = fmod(orbit[idx].theta, 2 * PI) / (2 * PI);

			if (ratio < 0)
				ratio += 1.0f;

			if (ratio < 1.0f / 3) {
				float t = ratio / (1.0f / 3);
				ox = cx + r - 2 * r * t;
				oy = cy + r;
			}
			else if (ratio < 2.0f / 3) {
				float t = (ratio - 1.0f / 3) / (1.0f / 3);
				ox = cx - r + r * t;
				oy = cy + r - 2 * r * t;
			}
			else {
				float t = (ratio - 2.0f / 3) / (1.0f / 3);
				ox = cx + r * t;
				oy = cy - r + 2 * r * t;
			}

			Rectangle(hDC, ox - os, oy - os, ox + os, oy + os);
		}
		else
			Rectangle(hDC, ox - os, oy - os, ox + os, oy + os);
	}
	else {
		if (orbit[selected].bgRect) {
			float ratio = fmod(orbit[idx].theta, 2 * PI) / (2 * PI);

			if (ratio < 0)
				ratio += 1.0f;

			if (ratio < 0.25f) {
				float t = ratio / 0.25f;
				ox = cx + r;
				oy = cy - r + 2 * r * t;
			}
			else if (ratio < 0.5f) {
				float t = (ratio - 0.25f) / 0.25f;
				ox = cx + r - 2 * r * t;
				oy = cy + r;
			}
			else if (ratio < 0.75f) {
				float t = (ratio - 0.5f) / 0.25f;
				ox = cx - r;
				oy = cy + r - 2 * r * t;
			}
			else {
				float t = (ratio - 0.75f) / 0.25f;
				ox = cx - r + 2 * r * t;
				oy = cy - r;
			}

			Ellipse(hDC, ox - os, oy - os, ox + os, oy + os);
		}
		else if (orbit[selected].bgTri) {
			float ratio = fmod(orbit[idx].theta, 2 * PI) / (2 * PI);

			if (ratio < 0)
				ratio += 1.0f;

			if (ratio < 1.0f / 3) {
				float t = ratio / (1.0f / 3);
				ox = cx + r - 2 * r * t;
				oy = cy + r;
			}
			else if (ratio < 2.0f / 3) {
				float t = (ratio - 1.0f / 3) / (1.0f / 3);
				ox = cx - r + r * t;
				oy = cy + r - 2 * r * t;
			}
			else {
				float t = (ratio - 2.0f / 3) / (1.0f / 3);
				ox = cx + r * t;
				oy = cy - r + 2 * r * t;
			}

			Ellipse(hDC, ox - os, oy - os, ox + os, oy + os);
		}
		else
			Ellipse(hDC, ox - os, oy - os, ox + os, oy + os);
	}

	if (crTurn)
		SetROP2(hDC, R2_COPYPEN);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawAll(HDC hDC, int idx, COLORREF centerCr[], int middleCirSize, BOOL crTurn) {
	int cx = orbit[idx].cx;
	int cy = orbit[idx].cy;

	// 격자
	Rectangle(hDC, cx - cellSize / 2 + 1, cy - cellSize / 2 + 1, cx + cellSize / 2, cy + cellSize / 2);

	// 중심원
	DrawCir(hDC, idx, centerCr[idx], middleCirSize, crTurn);

	// 원의 궤도
	DrawOrbit(hDC, idx, RGB(137, 217, 217), cellSize / 3, idx, crTurn);

	// 궤도를 따라 움직이는 원
	DrawOrbitCir(hDC, idx, cellSize / 2, idx, crTurn);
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
	WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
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


LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	PAINTSTRUCT ps;
	HDC hDC, mDC;
	HBITMAP hBitmap;
	HPEN hPen, oldPen;
	HBRUSH hBrush, oldBrush;


	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	cellSize = min(WndWidth, WndHeight) / 2;

	static int middleCirSize = 5;

	static COLORREF centerCr[4];
	static int midCrIdx;

	static int dir;
	static float baseSpeed;

	static int selected = -1;

	static int speedDir[4] = { 1,1,1,1 };

	static BOOL crTurn[4] = { FALSE };

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		for (int i = 0; i < 4; i++) {
			centerCr[i] = RGB(255, 0, 0);
		}

		SetTimer(hWnd, 1, 2000, NULL);

		for (int i = 0; i < 4; i++) {
			orbit[i].theta = 0;
			baseSpeed = (rand() % 5 + 1) * 0.01f;
			if (rand() % 2 == 0) {
				dir = 1;
				orbit[i].dir = dir;
			}
			else {
				dir = -1;
				orbit[i].dir = dir;
			}
			orbit[i].speed = baseSpeed * dir;
			orbit[i].size = rand() % 20 + 10;
			orbit[i].color = RGB(rand() % 256, rand() % 256, rand() % 256);
			orbit[i].isRect = FALSE;
			orbit[i].bgRect = FALSE;
			orbit[i].bgTri = FALSE;

			int gx = i % 2;
			int gy = i / 2;
			orbit[i].cx = gx * cellSize + cellSize / 2;
			orbit[i].cy = gy * cellSize + cellSize / 2;
			orbit[i].originalX = orbit[i].cx;
			orbit[i].originalY = orbit[i].cy;
			orbit[i].moved = FALSE;
		}

		break;
	case WM_TIMER:
		if (wParam == 1) {
			for (int i = 0; i < 4; i++) {
				centerCr[i] = RGB(rand() % 256, rand() % 256, rand() % 256);
			}
		}
		if (wParam == 2) {
			for (int i = 0; i < 4; i++) {
				orbit[i].theta += orbit[i].speed;
			}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam >= '1' && wParam <= '4') {
			int idx = wParam - '1';

			if (selected == idx)
				selected = -1;
			else
				selected = idx;
		}
		else if (wParam == 'c' || wParam == 'C') {
			if (selected != -1)
				orbit[selected].speed *= -1;
		}
		else if (wParam == 'm' || wParam == 'M') {
			if (selected != -1)
				orbit[selected].isRect = !orbit[selected].isRect;
		}
		else if (wParam == 'r' || wParam == 'R') {
			if (selected != -1) {
				orbit[selected].bgRect = !orbit[selected].bgRect;
				orbit[selected].bgTri = FALSE;
			}
		}
		else if (wParam == 't' || wParam == 'T') {
			if (selected != -1) {
				orbit[selected].bgTri = !orbit[selected].bgTri;
				orbit[selected].bgRect = FALSE;
			}
		}
		else if (wParam == 'q' || wParam == 'Q') {
			PostQuitMessage(0);
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONDOWN:
		if (selected != -1) {
			float speed = orbit[selected].speed;
			int dir;

			if (speed >= 0)
				dir = 1;
			else {
				dir = -1;
				speed = -speed;
			}

			speed += 0.01f * speedDir[selected];

			if (speed >= 0.1f) {
				speed = 0.1f;
				speedDir[selected] = -1;
			}
			else if (speed <= 0.01f) {
				speed = 0.01f;
				speedDir[selected] = 1;
			}

			orbit[selected].speed = speed * dir;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_RBUTTONDOWN:
		if (selected != -1) {
			int mx = LOWORD(lParam);
			int my = HIWORD(lParam);

			if (orbit[selected].moved == FALSE) {
				orbit[selected].cx = mx;
				orbit[selected].cy = my;
				orbit[selected].moved = TRUE;
			}
			else {
				orbit[selected].cx = orbit[selected].originalX;
				orbit[selected].cy = orbit[selected].originalY;
				orbit[selected].moved = FALSE;
			}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_RBUTTONDBLCLK:
		if (selected != -1) {
			int mx = LOWORD(lParam);
			int my = HIWORD(lParam);

			crTurn[selected] = !crTurn[selected];
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case ID_GAME_START:
			SetTimer(hWnd, 2, 10, NULL);
			break;
		case ID_GAME_STOP:
			KillTimer(hWnd, 2);
			break;
		case ID_GAME_QUIT:
			PostQuitMessage(0);
			break;
		case ID_SELECTION_1:
			selected = 0;
			break;
		case ID_SELECTION_2:
			selected = 1;
			break;
		case ID_SELECTION_3:
			selected = 2;
			break;
		case ID_SELECTION_4:
			selected = 3;
			break;
		case ID_SPEED_FAST:
			orbit[selected].speed = 0.1f * orbit[selected].dir;
			break;
		case ID_SPEED_MEDIUM:
			orbit[selected].speed = 0.05f * orbit[selected].dir;
			break;
		case ID_SPEED_SLOW:
			orbit[selected].speed = 0.01f * orbit[selected].dir;
			break;
		case ID_COLOR_CYAN:
			orbit[selected].color = RGB(0, 128, 128);
			break;
		case ID_COLOR_MEGANTA:
			orbit[selected].color = RGB(255, 0, 255);
			break;
		case ID_COLOR_YELLOW:
			orbit[selected].color = RGB(255, 255, 0);
			break;
		case ID_SHAPE_CIRLCE:
			orbit[selected].bgRect = FALSE;
			orbit[selected].bgTri = FALSE;
			break;
		case ID_SHAPE_RECTANGLE:
			orbit[selected].bgTri = FALSE;
			orbit[selected].bgRect = TRUE;
			break;
		case ID_SHAPE_TRIANGLE:
			orbit[selected].bgRect = FALSE;
			orbit[selected].bgTri = TRUE;
			break;
		}
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		SelectObject(mDC, (HBITMAP)hBitmap);

		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		for (int i = 0; i < 4; i++) {
			if (selected == i)
				continue;

			DrawAll(mDC, i, centerCr, middleCirSize, crTurn[i]);
		}

		if (selected != -1) {
			DrawAll(mDC, selected, centerCr, middleCirSize, crTurn[selected]);

			int cx = orbit[selected].cx;
			int cy = orbit[selected].cy;

			hPen = CreatePen(PS_SOLID, 3, RGB(0, 0, 0));
			oldPen = (HPEN)SelectObject(mDC, hPen);
			hBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
			oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

			Rectangle(mDC, cx - cellSize / 2 + 1, cy - cellSize / 2 + 1, cx + cellSize / 2, cy + cellSize / 2);

			SelectObject(mDC, oldPen);
			DeleteObject(hPen);
			SelectObject(mDC, oldBrush);
		}

		BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

		DeleteDC(mDC);
		DeleteObject(hBitmap);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		KillTimer(hWnd, 1);
		KillTimer(hWnd, 2);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}