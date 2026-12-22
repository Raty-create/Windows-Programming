#include <windows.h>
#include <tchar.h>
#include <time.h>

#define CELL 35
#define ROW 30
#define COL 30
#define ITEMIDX 100
#define STARTITEMCNT 60
#define DETACHED ROW + COL

typedef struct {
	int x, y;
	int size;
	int color;
	int dirX;
	int dirY;
} HERO;

HERO heroCir;

typedef struct {
	int x, y;
	int size;
	int color;
	int isAttached;
	int isActive;
	int isStacked;
} ITEM;

ITEM item[ITEMIDX];

int WndWidth, WndHeight, cellSize;

void DrawCir(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Ellipse(hDC, cx - s, cy - s, cx + s, cy + s);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawItem(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Rectangle(hDC, cx - s, cy - s, cx + s, cy + s);
	Rectangle(hDC, cx - s / 2, cy - s / 2, cx + s / 2, cy + s / 2);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

COLORREF itemCr[4] = { RGB(255, 0, 0),RGB(0, 255, 0) ,RGB(0, 0, 255) ,RGB(255, 255, 0) };
int attachedItem[ITEMIDX];
int attachedCount = 0;
int detachedItem[DETACHED];
int detachedCount = 0;

int tailDir = 0;
int tailDx = 0;
int tailDy = -1;


void ResetGame(HWND hWnd) {
	heroCir.x = rand() % COL;
	heroCir.y = 0;
	heroCir.size = cellSize * 4;
	heroCir.color = RGB(rand() % 256, rand() % 256, rand() % 256);
	heroCir.dirX = 0;
	heroCir.dirY = 1;

	for (int i = 0; i < ITEMIDX; i++) {
		item[i].isAttached = FALSE;
		item[i].isActive = FALSE;
	}

	for (int i = 0; i < STARTITEMCNT; i++) {
		int overlap;

		do {
			overlap = 0;

			item[i].x = rand() % (COL - 1);
			item[i].y = rand() % (ROW - 4) + 2;

			if (item[i].x == heroCir.x && item[i].y == heroCir.y) {
				overlap = 1;
				break;
			}

			for (int j = 0; j < i; j++) {
				if (item[j].isActive && item[j].x == item[i].x && item[j].y == item[i].y) {
					overlap = 1;
					break;
				}
			}
		} while (overlap == 1);

		item[i].color = itemCr[rand() % 4];
		item[i].size = cellSize * 4;
		item[i].isAttached = FALSE;
		item[i].isActive = TRUE;
		item[i].isStacked = FALSE;
	}

	attachedCount = 0;

	InvalidateRect(hWnd, NULL, TRUE);
}

void HeroSet() {
	heroCir.x = rand() % COL;
	heroCir.y = 0;
	heroCir.size = cellSize * 4;
	heroCir.color = RGB(rand() % 256, rand() % 256, rand() % 256);
	heroCir.dirX = 0;
	heroCir.dirY = 1;
}

void ItemSet(int mode, int x, int y) {
	if (mode == 0) {
		for (int i = 0; i < ITEMIDX; i++) {
			item[i].isActive = FALSE;
		}

		for (int i = 0; i < STARTITEMCNT; i++) {
			int overlap;

			do {
				overlap = 0;

				item[i].x = rand() % (COL - 1);
				item[i].y = rand() % (ROW - 4) + 2;

				if (item[i].x == heroCir.x && item[i].y == heroCir.y) {
					overlap = 1;
					break;
				}

				for (int j = 0; j < i; j++) {
					if (item[j].isActive && item[j].x == item[i].x && item[j].y == item[i].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);

			item[i].color = itemCr[rand() % 4];
			item[i].size = cellSize * 4;
			item[i].isAttached = FALSE;
			item[i].isActive = TRUE;
		}
	}
	else if (mode == 1) {
		for (int i = 0; i < ITEMIDX; i++) {
			if (item[i].isActive && item[i].x == x && item[i].y == y)
				return;
		}

		if (x >= 0 && x < COL && y >= 0 && y < ROW) {
			for (int i = 0; i < ITEMIDX; i++) {
				if (!item[i].isActive) {
					item[i].x = x;
					item[i].y = y;
					item[i].color = itemCr[rand() % 4];
					item[i].size = cellSize * 4;
					item[i].isAttached = FALSE;
					item[i].isActive = TRUE;
					item[i].isStacked = FALSE;

					break;
				}
			}
		}
	}
	else if (mode == 2) {
		for (int i = 0; i < ITEMIDX; i++) {
			if (item[i].isActive && !item[i].isAttached && item[i].x == x && item[i].y == y) {
				item[i].isActive = FALSE;
			}
		}
	}
}

int GetTopY(int x) {
	int topY = ROW;

	for (int i = 0; i < ITEMIDX; i++) {
		if (item[i].isActive && item[i].isStacked && item[i].x == x) {
			if (item[i].y < topY)
				topY = item[i].y;
		}
	}

	return topY;
}

void HandleBottomCollision() {
	heroCir.y = 0;

	if (tailDir == 0) {
		for (int i = 0; i < attachedCount; i++) {
			int idx = attachedItem[i];
			item[idx].isAttached = FALSE;
			item[idx].isStacked = TRUE;
			item[idx].y += 1;
		}
		attachedCount = 0;
	}
	else if (tailDir == 1) {
		for (int i = 0; i < attachedCount; i++) {
			int idx = attachedItem[i];
			item[idx].isAttached = FALSE;
			item[idx].isStacked = TRUE;
		}
		attachedCount = 0;
	}
	else if (tailDir == 2) {
		for (int i = 0; i < attachedCount; i++) {
			int idx = attachedItem[i];
			item[idx].isAttached = FALSE;
			item[idx].isStacked = TRUE;

			item[idx].y = ROW - tailDy * (attachedCount - i);
		}
		attachedCount = 0;
	}
	else if (tailDir == 3) {
		for (int i = 0; i < attachedCount; i++) {
			int idx = attachedItem[i];
			item[idx].isAttached = FALSE;
			item[idx].isStacked = TRUE;
		}
		attachedCount = 0;
	}
}

void HandleStackCollision(int x, int topY) {
	heroCir.y = 0;
	int j = 0;

	for (int i = 0; i < attachedCount; i++) {
		int idx = attachedItem[i];

		if (tailDir == 0) {
			item[idx].isStacked = TRUE;
			item[idx].x = x;
			item[idx].y = topY - 1 - i;
		}
		else if (tailDir == 1) {
			item[idx].isStacked = TRUE;
			item[idx].x = x + 1 + i;
			item[idx].y = topY - 1;
		}
		else if (tailDir == 3) {
			item[idx].isStacked = TRUE;
			item[idx].x = x - 1 - i;
			item[idx].y = topY - 1;
		}
	}
	for (int i = attachedCount - 1; i >= 0; i--) {
		int idx = attachedItem[i];

		if (tailDir == 2) {
			item[idx].isStacked = TRUE;
			item[idx].x = x;
			item[idx].y = topY - 1 - j;
			j++;
		}
	}

	attachedCount = 0;
}

void HandleItemCollision(int topY) {
	for (int i = 0; i < attachedCount; i++) {
		int idx = attachedItem[i];

		if (item[idx].y == topY) {
			item[idx].isAttached = FALSE;
		}
	}
}

void MoveHero() {
	int nextHeroX = heroCir.x + heroCir.dirX;
	int nextHeroY = heroCir.y + heroCir.dirY;

	int topY = GetTopY(nextHeroX);

	if (nextHeroX < 0) {
		heroCir.x = 0;
		return;
	}
	if (nextHeroX >= COL) {
		heroCir.x = COL - 1;
		return;
	}

	if (topY != ROW && nextHeroY >= topY) {
		HandleStackCollision(nextHeroX, topY);
		return;
	}
	if (nextHeroY >= ROW){
		HandleBottomCollision();
		return;
	}

	for (int i = 0; i < attachedCount; i++) {
		int idx = attachedItem[i];

		int topY2[ITEMIDX];
		topY2[i] = GetTopY(item[i].x);

		if (item[idx].y >= topY2[i]) {
			HandleStackCollision(item[idx].x, topY2[i]);
			return;
		}
	}

	heroCir.x = nextHeroX;
	heroCir.y = nextHeroY;
}

void UpdateTail() {
	for (int i = 0; i < attachedCount; i++) {
		int idx = attachedItem[i];

		if (item[idx].isAttached) {
			item[idx].x = heroCir.x + tailDx * (i + 1);
			item[idx].y = heroCir.y + tailDy * (i + 1);
		}
	}
}

void HandleCollision() {
	int prevHeroX = heroCir.x - heroCir.dirX;
	int prevHeroY = heroCir.y - heroCir.dirY;

	for (int i = 0; i < ITEMIDX; i++) {
		if (item[i].isActive && !item[i].isAttached && !item[i].isStacked && item[i].x == prevHeroX && item[i].y == prevHeroY) {
			item[i].isAttached = TRUE;

			attachedItem[attachedCount++] = i;
			break;
		}
	}
}

void CheckLine() {
	for (int y = ROW - 1; y >= 0; y--) {
		int firstColor = -1;
		int count = 0;
		bool isFullLine = true;

		for (int x = 0; x < COL; x++) {
			int foundIdx = -1;
			for (int i = 0; i < ITEMIDX; i++) {
				if (item[i].isActive && !item[i].isAttached && item[i].x == x && item[i].y == y) {
					foundIdx = i;
					break;
				}
			}

			if (foundIdx != -1) {
				if (firstColor == -1)
					firstColor = item[foundIdx].color;
				if (item[foundIdx].color != firstColor) {
					isFullLine = false;
					break;
				}
				count++;
			}
			else {
				isFullLine = false;
				break;
			}
		}

		if (isFullLine && count == COL) {
			for (int i = 0; i < ITEMIDX; i++) {
				if (item[i].isActive && !item[i].isAttached && item[i].y == y) {
					item[i].isActive = FALSE;
				}
			}

			for (int i = 0; i < ITEMIDX; i++) {
				if (item[i].isActive && !item[i].isAttached && item[i].y < y) {
					item[i].y += 1;
				}
			}
			break;
		}
	}
}

void RotateTail() {
	int nextDir = (tailDir + 1) % 4;
	int testDx, testDy;

	if (nextDir == 0) {
		testDx = 0; testDy = -1;
	}
	else if (nextDir == 1) {
		testDx = 1; testDy = 0;
	}
	else if (nextDir == 2) {
		testDx = 0; testDy = 1;
	}
	else if (nextDir == 3) {
		testDx = -1; testDy = 0;
	}

	int canRotate = 1;

	for (int i = 0; i < attachedCount; i++) {
		int nextX = heroCir.x + testDx * (i + 1);
		int nextY = heroCir.y + testDy * (i + 1);

		if (nextX < 0 || nextX >= COL || nextY < 0 || nextY >= ROW) {
			canRotate = 0;
			break;
		}

		for (int j = 0; j < ITEMIDX; j++) {
			if (item[j].isActive && !item[j].isAttached && item[j].x == nextX && item[j].y == nextY) {
				canRotate = 0;
				break;
			}
		}
	}

	if (canRotate == 1) {
		tailDir = nextDir;
		tailDx = testDx;
		tailDy = testDy;
	}
}

void UpdateGame() {
	MoveHero();
	UpdateTail();
	HandleCollision();
	CheckLine();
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
	WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	WndClass.lpszMenuName = NULL;
	WndClass.lpszClassName = lpszClass;
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	RegisterClassEx(&WndClass);
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 1024, 768, NULL, (HMENU)NULL, hInstance, NULL);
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

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	cellSize = min(WndWidth, WndHeight) / CELL;

	HPEN gridPen;
	HPEN oldPen;
	HBRUSH bgBrush;

	static int gx;
	static int gy;

	static int normalSpeed = 200;
	static int currentSpeed = 200;
	static int fastSpeed = 50;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		HeroSet();
		ItemSet(0, 0, 0);
		SetTimer(hWnd, 1, currentSpeed, NULL);

		break;
	case WM_TIMER:
		if (wParam == 1)
			UpdateGame();
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONDOWN:
		gx = LOWORD(lParam) / cellSize;
		gy = HIWORD(lParam) / cellSize;
		ItemSet(1, gx, gy);
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	case WM_RBUTTONDOWN:
		gx = LOWORD(lParam) / cellSize;
		gy = HIWORD(lParam) / cellSize;

		ItemSet(2, gx, gy);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_KEYDOWN:
		if (wParam == VK_LEFT) {
			heroCir.x -= 1;
		}
		else if (wParam == VK_RIGHT) {
			heroCir.x += 1;
		}
		else if (wParam == VK_UP) {
			heroCir.dirX = 0;
			heroCir.y -= 1;
		}
		else if (wParam == VK_DOWN) {
			heroCir.dirX = 0;
			heroCir.dirY = 1;

			if (currentSpeed != fastSpeed) {
				currentSpeed = fastSpeed;
				KillTimer(hWnd, 1);
				SetTimer(hWnd, 1, currentSpeed, NULL);
			}
		}
		else if (wParam == VK_RETURN) {
			RotateTail();
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_KEYUP:
		if (wParam == VK_DOWN) {
			currentSpeed = normalSpeed;
			KillTimer(hWnd, 1);
			SetTimer(hWnd, 1, currentSpeed, NULL);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam == 'r' || wParam == 'R') {
			ResetGame(hWnd);
		}
		else if (wParam == 'q' || wParam == 'Q') {
			PostQuitMessage(0);
		}
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		SelectObject(mDC, (HBITMAP)hBitmap);

		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		gridPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
		oldPen = (HPEN)SelectObject(mDC, gridPen);

		for (int y = 0; y < COL; y++) {
			for (int x = 0; x < ROW; x++) {
				Rectangle(mDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);
			}
		}

		SelectObject(mDC, oldPen);
		DeleteObject(gridPen);

		for (int i = 0; i < ITEMIDX; i++) {
			if (!item[i].isActive)
				continue;

			DrawItem(mDC, item[i].x, item[i].y, item[i].color, item[i].size);
		}

		DrawCir(mDC, heroCir.x, heroCir.y, heroCir.color, heroCir.size);

		BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

		DeleteDC(mDC);
		DeleteObject(hBitmap);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		KillTimer(hWnd, 1);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}