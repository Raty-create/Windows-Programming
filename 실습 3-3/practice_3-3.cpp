#include <windows.h>
#include <tchar.h>
#include <time.h>

#define CELL 40
#define ROW 40
#define COL 40
#define ObstacleCNT 20

typedef struct {
	int x, y;
	int size;
	int color;
	int dirX, dirY;
	int jumpDir;
	int moveCount;
	int moveLimit;
	int turnCount;
} HERO;

HERO heroCir, obstacle[ObstacleCNT];

typedef struct {
	int x, y;
	int size;
	int color;
	int dirX, dirY;
	int moveType;
	int spiralDir;
	int moveCount;
	int moveLimit;
	int turnCount;
	int path[1000][2];
	int pathIdx;
	int reverse;
	int dir;
	int isAttached;
} TAIL;

TAIL prey[20], tail[20];

int WndWidth, WndHeight, cellSize;

void DrawCir(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Ellipse(hDC, cx - s, cy - s, cx + s, cy + s);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawTri(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	POINT tri[3] = { {cx, cy - s},{cx - s, cy + s},{cx + s, cy + s} };
	Polygon(hDC, tri, 3);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawPrey(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Rectangle(hDC, cx - s, cy - s, cx + s, cy + s);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawTail(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Ellipse(hDC, cx - s, cy - s, cx + s, cy + s);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawObstacle(HDC hDC, int gx, int gy, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Rectangle(hDC, cx - s, cy - s, cx + s + 1, cy + s + 1);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

	hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
	oldPen = (HPEN)SelectObject(hDC, hPen);

	MoveToEx(hDC, cx - s, cy - s, NULL);
	LineTo(hDC, cx + s, cy + s);
	MoveToEx(hDC, cx + s, cy - s, NULL);
	LineTo(hDC, cx - s, cy + s);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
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
	
	HPEN gridPen;
	HPEN oldPen;
	HBRUSH bgBrush;

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	cellSize = min(WndWidth, WndHeight) / CELL;

	static int zigzagStep;
	static int moveAxis;

	static int startDir;
	static int speed = 100;

	static int overlap;

	static int preyCount = 20;
	static int tailCount = 0;
	
	static int turn = 1;

	static int attachedOrder[4];
	static int attachedCount = 0;

	static int mx, my, gx, gy, tailDx, tailDy, tailR;
	static int dx, dy, r;
	static int newTailCount;
	static BOOL isTriangle = FALSE;
	static int cutIdx;
	
	static int obstacleCount = 0;
	static int obstacleExist;

	static BOOL progressLeft = FALSE;
	static BOOL progressRight = FALSE;
	static BOOL progressUp = FALSE;
	static BOOL progressDown = FALSE;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		heroCir.x = rand() % 40;
		heroCir.y = rand() % 40;
		heroCir.size = cellSize * 5;
		heroCir.color = RGB(rand() % 256, rand() % 256, rand() % 256);
		heroCir.jumpDir = 0;
		heroCir.moveCount = 0;
		heroCir.moveLimit = 1;
		heroCir.turnCount = 0;
		
		startDir = rand() % 4;
		if (startDir == 0) {
			heroCir.dirX = 1; heroCir.dirY = 0;
			moveAxis = 0;
			zigzagStep = 1;
		}
		else if (startDir == 1) {
			heroCir.dirX = -1; heroCir.dirY = 0;
			moveAxis = 0;
			zigzagStep = 1;
		}
		else if (startDir == 2) {
			heroCir.dirX = 0; heroCir.dirY = 1;
			moveAxis = 1;
			zigzagStep = 1;
		}
		else {
			heroCir.dirX = 0; heroCir.dirY = -1;
			moveAxis = 1;
			zigzagStep = 1;
		}

		for (int i = 0; i < 20; i++) {
			prey[i].color = RGB(rand() % 256, rand() % 256, rand() % 256);
			prey[i].size = 60;

			do {
				overlap = 0;
				prey[i].x = rand() % 40;
				prey[i].y = rand() % 40;

				if (prey[i].x == heroCir.x && prey[i].y == heroCir.y) {
					overlap = 1;
					break;
				}

				for (int j = 0; j < i; j++) {
					if (prey[j].x == prey[i].x && prey[j].y == prey[i].y) {
						overlap = 1;
						break;
					}
				}

			} while (overlap == 1);
		}

		break;
	case WM_KEYDOWN:
		if (wParam == VK_LEFT) {
			heroCir.dirX = -1;
			heroCir.dirY = 0;
			moveAxis = 0;
		}
		else if (wParam == VK_RIGHT) {
			heroCir.dirX = 1;
			heroCir.dirY = 0;
			moveAxis = 0;
		}
		else if (wParam == VK_UP) {
			heroCir.dirX = 0;
			heroCir.dirY = -1;
			moveAxis = 1;
		}
		else if (wParam == VK_DOWN) {
			heroCir.dirX = 0;
			heroCir.dirY = 1;
			moveAxis = 1;
		}
		else if (wParam == VK_OEM_PLUS) {
			if (speed > 50)
				speed -= 10;
			else
				speed = 50;
			KillTimer(hWnd, 1);
			SetTimer(hWnd, 1, speed, NULL);
		}
		else if (wParam == VK_OEM_MINUS) {
			if (speed < 100)
				speed += 10;
			else
				speed = 100;
			KillTimer(hWnd, 1);
			SetTimer(hWnd, 1, speed, NULL);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam == 's' || wParam == 'S') {
			SetTimer(hWnd, 1, speed, NULL);
		}
		else if (wParam == 'j' || wParam == 'J') {
			if (heroCir.dirX == -1 && heroCir.dirY == 0)
				progressLeft = !progressLeft;
			else if (heroCir.dirX == 1 && heroCir.dirY == 0)
				progressRight = !progressRight;
			else if (heroCir.dirX == 0 && heroCir.dirY == -1)
				progressUp = !progressUp;
			else if (heroCir.dirX == 0 && heroCir.dirY == 1)
				progressDown = !progressDown;

			SetTimer(hWnd, 2, speed, NULL);
		}
		else if (wParam == 't' || wParam == 'T') {
			if (attachedCount == 0)
				return 0;

			int currentHeroCirX = heroCir.x;
			int currentHeroCirY = heroCir.y;
			int currentHeroCirColor = heroCir.color;
			int currentHeroCirSize = heroCir.size;

			int firstTail = attachedOrder[0];

			heroCir.x = tail[firstTail].x;
			heroCir.y = tail[firstTail].y;
			heroCir.color = tail[firstTail].color;
			heroCir.size = tail[firstTail].size;

			for (int i = 0; i < attachedCount - 1; i++) {
				int idx = attachedOrder[i];
				int next = attachedOrder[i + 1];

				tail[idx].x = tail[next].x;
				tail[idx].y = tail[next].y;
				tail[idx].color = tail[next].color;
				tail[idx].size = tail[next].size;
			}

			int last = attachedOrder[attachedCount - 1];

			tail[last].x = currentHeroCirX;
			tail[last].y = currentHeroCirY;
			tail[last].color = currentHeroCirColor;
			tail[last].size = currentHeroCirSize;
		}
		else if (wParam == 'p' || wParam == 'P') {
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 2);
		}
		else if (wParam == 'q' || wParam == 'Q') {
			PostQuitMessage(0);
		}
		
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONDOWN:
		mx = LOWORD(lParam);
		my = HIWORD(lParam);
		gx = LOWORD(lParam) / cellSize;
		gy = HIWORD(lParam) / cellSize;

		newTailCount = 0;

		if (gx > heroCir.x) {
			heroCir.dirX = 1;
			heroCir.dirY = 0;
			moveAxis = 0;
			heroCir.x += zigzagStep;
		}
		else if (gx < heroCir.x) {
			heroCir.dirX = -1;
			heroCir.dirY = 0;
			moveAxis = 0;
			heroCir.x -= zigzagStep;
		}
		else if (gy > heroCir.y) {
			heroCir.dirX = 0;
			heroCir.dirY = 1;
			moveAxis = 1;
			heroCir.y += zigzagStep;
		}
		else if (gy < heroCir.y) {
			heroCir.dirX = 0;
			heroCir.dirY = -1;
			moveAxis = 1;
			heroCir.y -= zigzagStep;
		}

		dx = mx - (heroCir.x * cellSize + cellSize / 2);
		dy = my - (heroCir.y * cellSize + cellSize / 2);
		r = (cellSize / 2) * heroCir.size / 100;

		if (dx * dx + dy * dy <= r * r) {
			for (int i = 0; i < tailCount; i++) {
				if (!tail[i].isAttached) {
					tail[newTailCount++] = tail[i];
				}
			}

			tailCount = newTailCount;
			attachedCount = 0;
		
			isTriangle = !isTriangle;
		}

		cutIdx = -1;
		for (int i = 0; i < attachedCount; i++) {
			int idx = attachedOrder[i];

			tailDx = mx - (tail[idx].x * cellSize + cellSize / 2);
			tailDy = my - (tail[idx].y * cellSize + cellSize / 2);
			tailR = (cellSize / 2) * tail[idx].size / 100;

			if (tailDx * tailDx + tailDy * tailDy <= tailR * tailR) {
				cutIdx = i;
				break;
			}
		}

		if (cutIdx != -1) {
			for (int i = cutIdx; i < attachedCount; i++) {
				int idx = attachedOrder[i];

				tail[idx].color = RGB(rand() % 256, rand() % 256, rand() % 256);
				tail[idx].size = cellSize * 4;
				tail[idx].isAttached = FALSE;
				tail[idx].moveType = rand() % 5 + 1;
				tail[idx].dir = 1;
			}
			attachedCount = cutIdx;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_RBUTTONDOWN:
		mx = LOWORD(lParam);
		my = HIWORD(lParam);
		gx = mx / cellSize;
		gy = my / cellSize;

		obstacleExist = 0;

		if (gx == heroCir.x && gy == heroCir.y)
			return 0;
		for (int i = 0; i < preyCount; i++) {
			if (gx == prey[i].x && gy == prey[i].y)
				return 0;
		}
		for (int i = 0; i < tailCount; i++) {
			if (gx == tail[i].x && gy == tail[i].y)
				return 0;
		}
		for (int i = 0; i < attachedCount; i++) {
			if (gx == tail[i].x && gy == tail[i].y)
				return 0;
		}
		for (int i = 0; i < obstacleCount; i++) {
			if (gx == obstacle[i].x && gy == obstacle[i].y) {
				obstacleExist = 1;
				return 0;
			}
		}

		if (gx >= 0 && gx < COL && gy >= 0 && gy < ROW) {
			if (!obstacleExist && obstacleCount < ObstacleCNT) {
				obstacle[obstacleCount].x = gx;
				obstacle[obstacleCount].y = gy;
				obstacle[obstacleCount].color = RGB(255, 0, 0);
				obstacle[obstacleCount].size = cellSize * 5;

				obstacleCount++;
			}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_TIMER:
		if (wParam == 1) {
			int oldHeroX = heroCir.x;
			int oldHeroY = heroCir.y;
			int nextHeroX = heroCir.x + heroCir.dirX;
			int nextHeroY = heroCir.y + heroCir.dirY;

			if (moveAxis == 0) {
				heroCir.x += heroCir.dirX;

				if (heroCir.x >= COL) {
					heroCir.x = COL - 1;
					heroCir.y += zigzagStep;
					heroCir.dirX = -1;
				}
				else if (heroCir.x < 0) {
					heroCir.x = 0;
					heroCir.y += zigzagStep;
					heroCir.dirX = 1;
				}

				if (heroCir.y >= ROW) {
					heroCir.y = ROW - 1;
					zigzagStep *= -1;
				}
				else if (heroCir.y < 0) {
					heroCir.y = 0;
					zigzagStep *= -1;
				}
			}
			else {
				heroCir.y += heroCir.dirY;

				if (heroCir.y >= ROW) {
					heroCir.y = ROW - 1;
					heroCir.x += zigzagStep;
					heroCir.dirY = -1;
				}
				else if (heroCir.y < 0) {
					heroCir.y = 0;
					heroCir.x += zigzagStep;
					heroCir.dirY = 1;
				}

				if (heroCir.x >= COL) {
					heroCir.x = COL - 1;
					zigzagStep *= -1;
				}
				else if (heroCir.x < 0) {
					heroCir.x = 0;
					zigzagStep *= -1;
				}
			}

			for (int i = 0; i < preyCount; i++) {
				if (heroCir.x == prey[i].x && heroCir.y == prey[i].y) {
					heroCir.color = prey[i].color;

					tail[tailCount].x = rand() % 39;
					tail[tailCount].y = rand() % 39;
					tail[tailCount].color = prey[i].color;
					tail[tailCount].size = cellSize * 4;
					tail[tailCount].moveType = rand() % 5 + 1;
					tail[tailCount].reverse = 0;
					tail[tailCount].pathIdx = 0;
					tail[tailCount].spiralDir = 0;
					tail[tailCount].moveCount = 0;
					tail[tailCount].moveLimit = 1;
					tail[tailCount].turnCount = 0;
					tail[tailCount].dir = 1;
					tail[tailCount].isAttached = FALSE;
					tailCount++;

					for (int j = i; j < preyCount - 1; j++) {
						prey[j] = prey[j + 1];
					}
					preyCount--;
					i--;
				}
			}

			for (int i = 0; i < tailCount; i++) {
				if (!tail[i].isAttached) {
					switch (tail[i].moveType) {
					case 1: {
						tail[i].x += tail[i].dir;

						if (tail[i].x >= 39 || tail[i].x <= 0)
							tail[i].dir *= -1;
						
						break;
					}
					case 2: {
						tail[i].y += tail[i].dir;

						if (tail[i].y >= 39 || tail[i].y <= 0)
							tail[i].dir *= -1;

						break;
					}
					case 3: {
						int hitObstacle = 0;
						for (int j = 0; j < obstacleCount; j++) {
							if (tail[i].x == obstacle[j].x && tail[i].y == obstacle[j].y) {
								hitObstacle = 1;
								break;
							}
						}

						if (!tail[i].reverse) {
							if (tail[i].pathIdx < 999) {
								tail[i].path[tail[i].pathIdx][0] = tail[i].x;
								tail[i].path[tail[i].pathIdx][1] = tail[i].y;
								tail[i].pathIdx++;
							}

							switch (tail[i].spiralDir) {
							case 0: tail[i].y -= 1; break;
							case 1: tail[i].x += 1; break;
							case 2: tail[i].y += 1; break;
							case 3: tail[i].x -= 1; break;
							}

							tail[i].moveCount++;

							if (tail[i].moveCount == tail[i].moveLimit) {
								tail[i].moveCount = 0;
								tail[i].spiralDir = (tail[i].spiralDir + 1) % 4;
								tail[i].turnCount++;

								if (tail[i].turnCount % 2 == 0) {
									tail[i].moveLimit++;
								}
							}

							if (hitObstacle || tail[i].x < 0 || tail[i].x >= COL || tail[i].y < 0 || tail[i].y >= ROW) {
								tail[i].reverse = 1;
								tail[i].pathIdx--;
							}
						}
						else {
							if (tail[i].pathIdx > 0) {
								tail[i].x = tail[i].path[tail[i].pathIdx][0];
								tail[i].y = tail[i].path[tail[i].pathIdx][1];
								tail[i].pathIdx--;
							}
							else {
								tail[i].reverse = 0;

								tail[i].spiralDir = 0;
								tail[i].moveCount = 0;
								tail[i].moveLimit = 1;
								tail[i].turnCount = 0;

								tail[i].pathIdx = 0;
							}

							if (hitObstacle || tail[i].x < 0 || tail[i].x >= COL || tail[i].y < 0 || tail[i].y >= ROW) {
								tail[i].reverse = 1;
								tail[i].pathIdx++;
							}
						}

						break;
					}
					case 4: {
						break;
					}
					case 5: {
						tail[i].size += 10 * tail[i].dir;

						if (tail[i].size >= cellSize * 5 || tail[i].size <= cellSize * 2)
							tail[i].dir *= -1;

						break;
					}
					}

					if ((heroCir.x == tail[i].x && heroCir.y == tail[i].y) || (oldHeroX == tail[i].x && oldHeroY == tail[i].y)) {
						tail[i].isAttached = TRUE;

						tail[i].dirX = heroCir.dirX;
						tail[i].dirY = heroCir.dirY;

						attachedOrder[attachedCount] = i;
						attachedCount++;
						/*else {
							int already = 0;
							for (int k = 0; k < attachedCount; k++) {
								if (attachedOrder[k] == i) {
									already = 1;
									break;
								}
							}

							if (!already) {
								int firstTail = attachedOrder[0];

								for (int j = 0; j < 3; j++)
									attachedOrder[j] = attachedOrder[j + 1];

								attachedOrder[3] = i;

								tail[firstTail].isAttached = TRUE;
							}
						}*/
					}
				}
			}
			int tailpx = oldHeroX;
			int tailpy = oldHeroY;

			for (int k = 0; k < attachedCount; k++) {
				int i = attachedOrder[k];

				int tailTempX = tail[i].x;
				int tailTempY = tail[i].y;

				tail[i].x = tailpx;
				tail[i].y = tailpy;

				tailpx = tailTempX;
				tailpy = tailTempY;
			}

			int baseSize = heroCir.size;
			int tailSizeIdx = 1;

			for (int k = 0; k < attachedCount; k++) {
				int i = attachedOrder[k];

				tail[i].size = baseSize - (k + 1) * 7;
				tail[i].color = heroCir.color;
			}

			int hitObstacle = 0;
			for (int i = 0; i < obstacleCount; i++) {
				if (obstacle[i].x == nextHeroX && obstacle[i].y == nextHeroY) {
					hitObstacle = 1;
					break;
				}
			}

			if (hitObstacle == 1) {
				if (heroCir.dirX != 0)
					heroCir.dirX *= -1;
				else if (heroCir.dirY != 0)
					heroCir.dirY *= -1;
			}

			for (int i = 0; i < tailCount; i++) {
				if (!tail[i].isAttached) {
					for (int j = 0; j < ObstacleCNT; j++) {
						if (obstacle[j].x == tail[i].x && obstacle[j].y == tail[i].y) {
							if (tail[i].dir != 0)
								tail[i].dir *= -1;

							break;
						}
					}
				}
			}
		}

		if (wParam == 2) {
			if (progressLeft) {
				switch (heroCir.jumpDir) {
				case 0: heroCir.y -= 1; break;
				case 1: heroCir.x -= 1; break;
				case 2: heroCir.y += 1; break;
				case 3: heroCir.x -= 1; break;
				}

				heroCir.moveCount++;

				if (heroCir.moveCount == heroCir.moveLimit) {
					heroCir.moveCount = 0;
					heroCir.jumpDir = (heroCir.jumpDir + 1) % 4;
				}

				if (heroCir.x <= 0 || heroCir.y < 0 || heroCir.y > ROW - 1)
					progressLeft = FALSE;
			}
			else if (progressRight) {
				switch (heroCir.jumpDir) {
				case 0: heroCir.y -= 1; break;
				case 1: heroCir.x += 1; break;
				case 2: heroCir.y += 1; break;
				case 3: heroCir.x += 1; break;
				}

				heroCir.moveCount++;

				if (heroCir.moveCount == heroCir.moveLimit) {
					heroCir.moveCount = 0;
					heroCir.jumpDir = (heroCir.jumpDir + 1) % 4;
				}

				if (heroCir.x > COL - 1 || heroCir.y < 0 || heroCir.y > ROW - 1)
					progressRight = FALSE;
			}
			else if (progressUp) {
				switch (heroCir.jumpDir) {
				case 0: heroCir.x -= 1; break;
				case 1: heroCir.y -= 1; break;
				case 2: heroCir.x += 1; break;
				case 3: heroCir.y -= 1; break;
				}

				heroCir.moveCount++;

				if (heroCir.moveCount == heroCir.moveLimit) {
					heroCir.moveCount = 0;
					heroCir.jumpDir = (heroCir.jumpDir + 1) % 4;
				}

				if (heroCir.x > COL - 1 || heroCir.x < 0 || heroCir.y < 0)
					progressUp = FALSE;
			}
			else if (progressDown) {
				switch (heroCir.jumpDir) {
				case 0: heroCir.x += 1; break;
				case 1: heroCir.y += 1; break;
				case 2: heroCir.x -= 1; break;
				case 3: heroCir.y += 1; break;
				}

				heroCir.moveCount++;

				if (heroCir.moveCount == heroCir.moveLimit) {
					heroCir.moveCount = 0;
					heroCir.jumpDir = (heroCir.jumpDir + 1) % 4;
				}

				if (heroCir.x > COL - 1 || heroCir.x < 0 || heroCir.y > ROW - 1)
					progressDown = FALSE;
			}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		SelectObject(mDC, (HBITMAP)hBitmap);

		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		gridPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
		oldPen = (HPEN)SelectObject(mDC, gridPen);

		for (int y = 0; y < 40; y++) {
			for (int x = 0; x < 40; x++) {
				Rectangle(mDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);
			}
		}

		SelectObject(mDC, oldPen);
		DeleteObject(gridPen);

		if (isTriangle)
			DrawTri(mDC, heroCir.x, heroCir.y, heroCir.color, heroCir.size);
		else
			DrawCir(mDC, heroCir.x, heroCir.y, heroCir.color, heroCir.size);

		for (int i = 0; i < preyCount; i++) {
			DrawPrey(mDC, prey[i].x, prey[i].y, prey[i].color, prey[i].size);
		}
		
		for (int i = 0; i < tailCount; i++) {
			DrawTail(mDC, tail[i].x, tail[i].y, tail[i].color, tail[i].size);
		}

		for (int i = 0; i < obstacleCount; i++) {
			DrawObstacle(mDC, obstacle[i].x, obstacle[i].y, obstacle[i].color, obstacle[i].size);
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