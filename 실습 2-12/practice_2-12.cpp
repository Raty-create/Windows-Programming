#include <windows.h>
#include <tchar.h>
#include <time.h>

typedef struct {
	int x, y;
	int shape;
	int color;
	int size;
	int number;

	int originalShape;
	int changeTimer;
	int originalColor;
	int originalSize;
} Stone;

int width, height, cellSize;

void DrawStone(HDC hDC, int gx, int gy, int shape, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	switch (shape) {
	case 0: {
		POINT pt[3] = { {cx, cy - s}, {cx - s, cy + s}, {cx + s, cy + s} };
		Polygon(hDC, pt, 3);
		break;
	}
	case 1: {
		Rectangle(hDC, cx - s, cy - s, cx + s, cy + s);
		break;
	}
	case 2: {
		Ellipse(hDC, cx - s, cy - s, cx + s, cy + s);
		break;
	}
	case 3: {
		Ellipse(hDC, cx - s / 2, cy - s, cx + s / 2, cy + s);
		break;
	}
	case 4: {
		POINT pt[3] = { {cx, cy + s}, {cx - s, cy - s}, {cx + s, cy - s} };
		Polygon(hDC, pt, 3);
		break;
	}
	case 5: {
		POINT pt[4] = { {cx, cy - s}, {cx - s, cy},{cx, cy + s},{cx + s, cy} };
		Polygon(hDC, pt, 4);
		break;
	}
	}

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

}

void DrawObstacle(HDC hDC, int gx, int gy, COLORREF color, int size, int number) {
	int s = (cellSize / 2) * size / 100;

	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Rectangle(hDC, cx - cellSize / 2, cy - cellSize / 2, cx + cellSize / 2, cy + cellSize / 2);

	if (number != 0) {
		TCHAR num[2];

		wsprintf(num, L"%d", number);

		SetBkMode(hDC, TRANSPARENT);

		SIZE textSize;
		GetTextExtentPoint32(hDC, num, lstrlen(num), &textSize);

		TextOut(hDC, cx - textSize.cx / 2, cy - textSize.cy / 2, num, lstrlen(num));
	}

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawStoneChg(HDC hDC, int gx, int gy, int shape, COLORREF color, int size) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	switch (shape) {
	case 0: {
		POINT pt[3] = { {cx, cy - s}, {cx - s, cy + s}, {cx + s, cy + s} };
		Polygon(hDC, pt, 3);
		break;
	}
	case 1: {
		Rectangle(hDC, cx - s, cy - s, cx + s, cy + s);
		break;
	}
	case 2: {
		Ellipse(hDC, cx - s, cy - s, cx + s, cy + s);
		break;
	}
	case 3: {
		Ellipse(hDC, cx - s / 2, cy - s, cx + s / 2, cy + s);
		break;
	}
	case 4: {
		POINT pt[3] = { {cx, cy + s}, {cx - s, cy - s}, {cx + s, cy - s} };
		Polygon(hDC, pt, 3);
		break;
	}
	case 5: {
		POINT pt[4] = { {cx, cy - s}, {cx - s, cy},{cx, cy + s},{cx + s, cy} };
		Polygon(hDC, pt, 4);
		break;
	}
	}

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);
	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Game";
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL, 0, 0, 1024, 768, NULL, (HMENU)NULL, hInstance, NULL);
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
	HDC hDC;

	static BOOL pressM = FALSE;

	static int turn = 0;

	RECT rect;
	GetClientRect(hWnd, &rect);

	width = rect.right - rect.left;
	height = rect.bottom - rect.top;

	cellSize = min(width, height) / 40;

	static Stone p1, p2, goal, ob[10], chg[5], chgSizeDown[6], chgSizeUp[6], stoneChg[6];

	static int shrinkStone[6] = { 1,1,2,2,3,3 };
	static int expandStone[6] = { 1,1,2,2,3,3 };

	static int shape[6] = { 0,1,2,3,4,5 };
	static int shapeChg[6] = { 0,1,2,3,4,5 };

	COLORREF stoneColor[5] = { RGB(0, 255, 255), RGB(0, 255, 0), RGB(0, 0, 255), RGB(255, 255, 0), RGB(255, 0, 255) };
	COLORREF obColor = RGB(255, 0, 0);
	COLORREF chgCr[5] = { RGB(0, 255, 255),	RGB(0, 255, 0), RGB(0, 0, 255), RGB(255, 255, 0), RGB(255, 0, 255) };
	COLORREF chgSizeDownCr = RGB(0, 100, 100);
	COLORREF chgSizeUpCr = RGB(117, 224, 224);
	COLORREF stoneChgCr = RGB(245, 153, 15);

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		p1.originalShape = p1.shape;
		p1.changeTimer = 0;
		p2.originalShape = p2.shape;
		p2.changeTimer = 0;

		p1.size = rand() % 120 + 60;
		p2.size = rand() % 120 + 60;
		goal.size = rand() % 120 + 60;

		p1.x = 0;
		p1.y = 0;

		p2.x = 39;
		p2.y = 0;

		goal.x = 20;
		goal.y = 39;

		for (int i = 0; i < 4; i++) {
			int j = rand() % 6;
			int temp = shape[i];
			shape[i] = shape[j];
			shape[j] = temp;
		}

		p1.shape = shape[0];
		p2.shape = shape[1];
		goal.shape = shape[2];

		for (int i = 0; i < 6; i++) {
			do {
				shapeChg[i] = rand() % 6;
			} while (shapeChg[i] == p1.shape || shapeChg[i] == p2.shape);
		}
		for (int i = 0; i < 6; i++) {
			stoneChg[i].shape = shapeChg[i];
			stoneChg[i].size = 100;
		}

		for (int i = 0; i < 5; i++) {
			int j = rand() % 5;
			int tempColor = stoneColor[i];
			stoneColor[i] = stoneColor[j];
			stoneColor[j] = tempColor;
		}

		p1.color = stoneColor[0];
		p2.color = stoneColor[1];
		goal.color = stoneColor[2];

		for (int i = 0; i < 6; i++) {
			int j = rand() % 6;
			int tempShrink = shrinkStone[i];
			shrinkStone[i] = shrinkStone[j];
			shrinkStone[j] = tempShrink;
		}

		for (int i = 0; i < 6; i++) {
			int j = rand() % 6;
			int tempExpand = expandStone[i];
			expandStone[i] = expandStone[j];
			expandStone[j] = tempExpand;
		}

		// 장애물 생성
		for (int i = 0; i < 10; i++) {
			int overlap = 0;
			do {
				ob[i].x = rand() % 40;
				ob[i].y = rand() % 40;

				if ((ob[i].x == p1.x && ob[i].y == p1.y) || (ob[i].x == p2.x && ob[i].y == p2.y) || (ob[i].x == goal.x && ob[i].y == goal.y)) {
					overlap = 1;
					break;
				}

				for (int j = 0; j < i; j++) {
					if (ob[i].x == ob[j].x && ob[i].y == ob[j].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);
		}

		// 색 변경 도형 생성
		for (int i = 0; i < 5; i++) {
			int overlap;
			do {
				overlap = 0;

				chg[i].x = rand() % 40;
				chg[i].y = rand() % 40;

				for (int j = 0; j < 10; j++) {
					if ((chg[i].x == p1.x && chg[i].y == p1.y) || (chg[i].x == p2.x && chg[i].y == p2.y) || (chg[i].x == goal.x && chg[i].y == goal.y) ||
						(chg[i].x == ob[j].x && chg[i].y == ob[j].y)) {
						overlap = 1;
						break;
					}
				}

				for (int k = 0; k < i; k++) {
					if (chg[i].x == chg[k].x && chg[i].y == chg[k].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);
		}

		// 축소 도형 생성
		for (int i = 0; i < 6; i++) {
			int overlap;
			do {
				overlap = 0;

				chgSizeDown[i].x = rand() % 40;
				chgSizeDown[i].y = rand() % 40;

				for (int j = 0; j < 10; j++) {
					if ((chgSizeDown[i].x == p1.x && chgSizeDown[i].y == p1.y) || (chgSizeDown[i].x == p2.x && chgSizeDown[i].y == p2.y) || (chgSizeDown[i].x == goal.x && chgSizeDown[i].y == goal.y) ||
						(chgSizeDown[i].x == ob[j].x && chgSizeDown[i].y == ob[j].y)) {
						overlap = 1;
						break;
					}
				}
				for (int k = 0; k < 5; k++) {
					if (chgSizeDown[i].x == chg[k].x && chgSizeDown[i].y == chg[k].y) {
						overlap = 1;
						break;
					}
				}

				for (int r = 0; r < i; r++) {
					if (chgSizeDown[i].x == chgSizeDown[r].x && chgSizeDown[i].y == chgSizeDown[r].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);
		}

		// 확대 도형 생성
		for (int i = 0; i < 6; i++) {
			int overlap;
			do {
				overlap = 0;

				chgSizeUp[i].x = rand() % 40;
				chgSizeUp[i].y = rand() % 40;

				for (int j = 0; j < 10; j++) {
					if ((chgSizeUp[i].x == p1.x && chgSizeUp[i].y == p1.y) || (chgSizeUp[i].x == p2.x && chgSizeUp[i].y == p2.y) || (chgSizeUp[i].x == goal.x && chgSizeUp[i].y == goal.y) ||
						(chgSizeUp[i].x == ob[j].x && chgSizeUp[i].y == ob[j].y)) {
						overlap = 1;
						break;
					}
				}
				for (int k = 0; k < 5; k++) {
					if (chgSizeUp[i].x == chg[k].x && chgSizeUp[i].y == chg[k].y) {
						overlap = 1;
						break;
					}
				}
				for (int t = 0; t < 6; t++) {
					if (chgSizeUp[i].x == chgSizeDown[i].x && chgSizeUp[i].y == chgSizeDown[t].y) {
						overlap = 1;
						break;
					}
				}

				for (int r = 0; r < i; r++) {
					if (chgSizeUp[i].x == chgSizeUp[r].x && chgSizeUp[i].y == chgSizeUp[r].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);
		}

		// 모양 변경 칸 생성
		for (int i = 0; i < 6; i++) {
			int overlap;
			do {
				overlap = 0;

				stoneChg[i].x = rand() % 40;
				stoneChg[i].y = rand() % 40;

				for (int j = 0; j < 10; j++) {
					if ((stoneChg[i].x == p1.x && stoneChg[i].y == p1.y) || (stoneChg[i].x == p2.x && stoneChg[i].y == p2.y) || (stoneChg[i].x == goal.x && stoneChg[i].y == goal.y) ||
						(stoneChg[i].x == ob[j].x && stoneChg[i].y == ob[j].y)) {
						overlap = 1;
						break;
					}
				}
				for (int k = 0; k < 5; k++) {
					if (stoneChg[i].x == chg[k].x && stoneChg[i].y == chg[k].y) {
						overlap = 1;
						break;
					}
				}
				for (int t = 0; t < 6; t++) {
					if (stoneChg[i].x == chgSizeDown[t].x && stoneChg[i].y == chgSizeDown[t].y) {
						overlap = 1;
						break;
					}
				}

				for (int r = 0; r < 6; r++) {
					if (stoneChg[i].x == chgSizeUp[r].x && stoneChg[i].y == chgSizeUp[r].y) {
						overlap = 1;
						break;
					}
				}
				for (int s = 0; s < i; s++) {
					if (stoneChg[i].x == stoneChg[s].x && stoneChg[i].y == stoneChg[s].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);
		}


		p1.originalColor = p1.color;
		p1.originalSize = p1.size;
		p2.originalColor = p2.color;
		p2.originalSize = p2.size;

		break;
	case WM_KEYDOWN: {
		int prev1X = p1.x;
		int prev1Y = p1.y;
		int prev2X = p2.x;
		int prev2Y = p2.y;

		int moved = 0;

		switch (wParam) {
		case 'W': {
			if (turn == 0 && p1.y > 0) {
				p1.y--;
				moved = 1;
			}
			break;
		}
		case 'A': {
			if (turn == 0 && p1.x > 0) {
				p1.x--;
				moved = 1;
			}
			break;
		}
		case 'S': {
			if (turn == 0 && p1.y < 39) {
				p1.y++;
				moved = 1;
			}
			break;
		}
		case 'D': {
			if (turn == 0 && p1.x < 39) {
				p1.x++;
				moved = 1;
			}
			break;
		}

		case 'I': {
			if (turn == 1 && p2.y > 0) {
				p2.y--;
				moved = 2;
			}
			break;
		}
		case 'J': {
			if (turn == 1 && p2.x > 0) {
				p2.x--;
				moved = 2;
			}
			break;
		}
		case 'K': {
			if (turn == 1 && p2.y < 39) {
				p2.y++;
				moved = 2;
			}
			break;
		}
		case 'L': {
			if (turn == 1 && p2.x < 39) {
				p2.x++;
				moved = 2;
			}
			break;
		}
		case 'M': {
			pressM = !pressM;
			InvalidateRect(hWnd, NULL, true);
		}
		}
		if (moved == 1) {
			if (p1.changeTimer > 0) {
				p1.changeTimer--;
				if (p1.changeTimer == 0)
					p1.shape = p1.originalShape;
			}
			turn = 1;
		}
		else if (moved == 2) {
			if (p2.changeTimer > 0) {
				p2.changeTimer--;
				if (p2.changeTimer == 0)
					p2.shape = p2.originalShape;
			}
			turn = 0;
		}

		// 게임 승리 조건
		if ((p1.x == goal.x) && (p1.y == goal.y) && (p1.shape == goal.shape) && (p1.color == goal.color) && (p1.size == goal.size)) {
			PostQuitMessage(0);
		}
		else if ((p2.x == goal.x) && (p2.y == goal.y) && (p2.shape == goal.shape) && (p2.color == goal.color) && (p2.size == goal.size)) {
			PostQuitMessage(0);
		}

		// 장애물 충돌
		for (int i = 0; i < 10; i++) {
			if ((p1.x == ob[i].x) && (p1.y == ob[i].y)) {
				p1.x = prev1X;
				p1.y = prev1Y;
				break;
			}
		}
		for (int i = 0; i < 10; i++) {
			if ((p2.x == ob[i].x) && (p2.y == ob[i].y)) {
				p2.x = prev2X;
				p2.y = prev2Y;
				break;
			}
		}
		// 색 변경
		for (int i = 0; i < 5; i++) {
			if (p1.x == chg[i].x && p1.y == chg[i].y) {
				p1.color = chgCr[i];
				break;
			}
		}
		for (int i = 0; i < 5; i++) {
			if (p2.x == chg[i].x && p2.y == chg[i].y) {
				p2.color = chgCr[i];
				break;
			}
		}
		// 축소 시키기
		for (int i = 0; i < 6; i++) {
			if (p1.x == chgSizeDown[i].x && p1.y == chgSizeDown[i].y ) {
				if (shrinkStone[i] == 1) {
					p1.size -= p1.size / 10;
				}
				else if (shrinkStone[i] == 2) {
					p1.size -= p1.size / 20;
				}
				else if (shrinkStone[i] == 3) {
					p1.size -= p1.size / 30;
				}
				if (p1.size < 50 && (p1.x == chgSizeDown[i].x) && (p1.y == chgSizeDown[i].y)) {
					p1.size = 50;
					p1.x = prev1X;
					p1.y = prev1Y;
					break;
				}
			}
		}
		for (int i = 0; i < 6; i++) {
			if (p2.x == chgSizeDown[i].x && p2.y == chgSizeDown[i].y) {
				if (shrinkStone[i] == 1) {
					p2.size -= p2.size / 10;
				}
				else if (shrinkStone[i] == 2) {
					p2.size -= p2.size / 20;
				}
				else if (shrinkStone[i] == 3) {
					p2.size -= p2.size / 30;
				}
				if (p2.size < 50 && (p2.x == chgSizeDown[i].x) && (p2.y == chgSizeDown[i].y)) {
					p2.size = 50;
					p2.x = prev2X;
					p2.y = prev2Y;
					break;
				}
			}
		}
		// 확대 시키기
		for (int i = 0; i < 6; i++) {
			if (p1.x == chgSizeUp[i].x && p1.y == chgSizeUp[i].y) {
				if (shrinkStone[i] == 1) {
					p1.size += p1.size / 10;
				}
				else if (shrinkStone[i] == 2) {
					p1.size += p1.size / 20;
				}
				else if (shrinkStone[i] == 3) {
					p1.size += p1.size / 30;
				}
				if (p1.size > 300 && (p1.x == chgSizeUp[i].x) && (p1.y == chgSizeUp[i].y)) {
					p1.size = 300;
					p1.x = prev1X;
					p1.y = prev1Y;
					break;
				}
			}
		}
		for (int i = 0; i < 6; i++) {
			if (p2.x == chgSizeUp[i].x && p2.y == chgSizeUp[i].y) {
				if (shrinkStone[i] == 1) {
					p2.size += p2.size / 10;
				}
				else if (shrinkStone[i] == 2) {
					p2.size += p2.size / 20;
				}
				else if (shrinkStone[i] == 3) {
					p2.size += p2.size / 30;
				}
				if (p2.size > 300 && (p2.x == chgSizeUp[i].x) && (p2.y == chgSizeUp[i].y)) {
					p2.size = 300;
					p2.x = prev2X;
					p2.y = prev2Y;
					break;
				}
			}
		}
		// 모양 변경하기
		for (int i = 0; i < 6; i++) {
			if (p1.x == stoneChg[i].x && p1.y == stoneChg[i].y) {
				p1.shape = stoneChg[i].shape;
				p1.changeTimer = 20;
				break;
			}
		}
		for (int i = 0; i < 6; i++) {
			if (p2.x == stoneChg[i].x && p2.y == stoneChg[i].y) {
				p2.shape = stoneChg[i].shape;
				p2.changeTimer = 20;
				break;
			}
		}
		
		InvalidateRect(hWnd, NULL, true);
	}
	break;
	case WM_KEYUP:

		break;
	case WM_CHAR:
		hDC = GetDC(hWnd);

		if (wParam == 'q') {
			PostQuitMessage(0);
		}
		else if (wParam == 'r') {
			p1.x = p1.y = p2.y = 0;
			p2.x = 39;

			p1.size = rand() % 120 + 60;
			p2.size = rand() % 120 + 60;
			goal.size = rand() % 120 + 60;

			turn = 0;

			for (int i = 0; i < 4; i++) {
				int j = rand() % 6;
				int temp = shape[i];
				shape[i] = shape[j];
				shape[j] = temp;
			}

			p1.shape = shape[0];
			p2.shape = shape[1];
			goal.shape = shape[2];

			for (int i = 0; i < 6; i++) {
				do {
					shapeChg[i] = rand() % 6;
				} while (shapeChg[i] == p1.shape || shapeChg[i] == p2.shape);
			}
			for (int i = 0; i < 6; i++) {
				stoneChg[i].shape = shapeChg[i];
				stoneChg[i].size = 100;
			}

			for (int i = 0; i < 5; i++) {
				int j = rand() % 5;
				int tempColor = stoneColor[i];
				stoneColor[i] = stoneColor[j];
				stoneColor[j] = tempColor;
			}

			p1.color = stoneColor[0];
			p2.color = stoneColor[1];
			goal.color = stoneColor[2];

			for (int i = 0; i < 6; i++) {
				int j = rand() % 6;
				int tempShrink = shrinkStone[i];
				shrinkStone[i] = shrinkStone[j];
				shrinkStone[j] = tempShrink;
			}

			for (int i = 0; i < 6; i++) {
				int j = rand() % 6;
				int tempExpand = expandStone[i];
				expandStone[i] = expandStone[j];
				expandStone[j] = tempExpand;
			}

			// 장애물 생성
			for (int i = 0; i < 10; i++) {
				int overlap = 0;
				do {
					ob[i].x = rand() % 40;
					ob[i].y = rand() % 40;

					if ((ob[i].x == p1.x && ob[i].y == p1.y) || (ob[i].x == p2.x && ob[i].y == p2.y) || (ob[i].x == goal.x && ob[i].y == goal.y)) {
						overlap = 1;
						break;
					}

					for (int j = 0; j < i; j++) {
						if (ob[i].x == ob[j].x && ob[i].y == ob[j].y) {
							overlap = 1;
							break;
						}
					}
				} while (overlap == 1);
			}

			// 색 변경 도형 생성
			for (int i = 0; i < 5; i++) {
				int overlap;
				do {
					overlap = 0;

					chg[i].x = rand() % 40;
					chg[i].y = rand() % 40;

					for (int j = 0; j < 10; j++) {
						if ((chg[i].x == p1.x && chg[i].y == p1.y) || (chg[i].x == p2.x && chg[i].y == p2.y) || (chg[i].x == goal.x && chg[i].y == goal.y) ||
							(chg[i].x == ob[j].x && chg[i].y == ob[j].y)) {
							overlap = 1;
							break;
						}
					}

					for (int k = 0; k < i; k++) {
						if (chg[i].x == chg[k].x && chg[i].y == chg[k].y) {
							overlap = 1;
							break;
						}
					}
				} while (overlap == 1);
			}

			// 축소 도형 생성
			for (int i = 0; i < 6; i++) {
				int overlap;
				do {
					overlap = 0;

					chgSizeDown[i].x = rand() % 40;
					chgSizeDown[i].y = rand() % 40;

					for (int j = 0; j < 10; j++) {
						if ((chgSizeDown[i].x == p1.x && chgSizeDown[i].y == p1.y) || (chgSizeDown[i].x == p2.x && chgSizeDown[i].y == p2.y) || (chgSizeDown[i].x == goal.x && chgSizeDown[i].y == goal.y) ||
							(chgSizeDown[i].x == ob[j].x && chgSizeDown[i].y == ob[j].y)) {
							overlap = 1;
							break;
						}
					}
					for (int k = 0; k < 5; k++) {
						if (chgSizeDown[i].x == chg[k].x && chgSizeDown[i].y == chg[k].y) {
							overlap = 1;
							break;
						}
					}

					for (int r = 0; r < i; r++) {
						if (chgSizeDown[i].x == chgSizeDown[r].x && chgSizeDown[i].y == chgSizeDown[r].y) {
							overlap = 1;
							break;
						}
					}
				} while (overlap == 1);
			}

			// 확대 도형 생성
			for (int i = 0; i < 6; i++) {
				int overlap;
				do {
					overlap = 0;

					chgSizeUp[i].x = rand() % 40;
					chgSizeUp[i].y = rand() % 40;

					for (int j = 0; j < 10; j++) {
						if ((chgSizeUp[i].x == p1.x && chgSizeUp[i].y == p1.y) || (chgSizeUp[i].x == p2.x && chgSizeUp[i].y == p2.y) || (chgSizeUp[i].x == goal.x && chgSizeUp[i].y == goal.y) ||
							(chgSizeUp[i].x == ob[j].x && chgSizeUp[i].y == ob[j].y)) {
							overlap = 1;
							break;
						}
					}
					for (int k = 0; k < 5; k++) {
						if (chgSizeUp[i].x == chg[k].x && chgSizeUp[i].y == chg[k].y) {
							overlap = 1;
							break;
						}
					}
					for (int t = 0; t < 6; t++) {
						if (chgSizeUp[i].x == chgSizeDown[i].x && chgSizeUp[i].y == chgSizeDown[t].y) {
							overlap = 1;
							break;
						}
					}

					for (int r = 0; r < i; r++) {
						if (chgSizeUp[i].x == chgSizeUp[r].x && chgSizeUp[i].y == chgSizeUp[r].y) {
							overlap = 1;
							break;
						}
					}
				} while (overlap == 1);
			}

			// 모양 변경 칸 생성
			for (int i = 0; i < 6; i++) {
				int overlap;
				do {
					overlap = 0;

					stoneChg[i].x = rand() % 40;
					stoneChg[i].y = rand() % 40;

					for (int j = 0; j < 10; j++) {
						if ((stoneChg[i].x == p1.x && stoneChg[i].y == p1.y) || (stoneChg[i].x == p2.x && stoneChg[i].y == p2.y) || (stoneChg[i].x == goal.x && stoneChg[i].y == goal.y) ||
							(stoneChg[i].x == ob[j].x && stoneChg[i].y == ob[j].y)) {
							overlap = 1;
							break;
						}
					}
					for (int k = 0; k < 5; k++) {
						if (stoneChg[i].x == chg[k].x && stoneChg[i].y == chg[k].y) {
							overlap = 1;
							break;
						}
					}
					for (int t = 0; t < 6; t++) {
						if (stoneChg[i].x == chgSizeDown[t].x && stoneChg[i].y == chgSizeDown[t].y) {
							overlap = 1;
							break;
						}
					}

					for (int r = 0; r < 6; r++) {
						if (stoneChg[i].x == chgSizeUp[r].x && stoneChg[i].y == chgSizeUp[r].y) {
							overlap = 1;
							break;
						}
					}
					for (int s = 0; s < i; s++) {
						if (stoneChg[i].x == stoneChg[s].x && stoneChg[i].y == stoneChg[s].y) {
							overlap = 1;
							break;
						}
					}
				} while (overlap == 1);
			}

			InvalidateRect(hWnd, NULL, true);
		}

		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		for (int y = 0; y < 40; y++) {
			for (int x = 0; x < 40; x++) {
				Rectangle(hDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);
			}
		}

		DrawStone(hDC, p1.x, p1.y, p1.shape, p1.color, p1.size);
		DrawStone(hDC, p2.x, p2.y, p2.shape, p2.color, p2.size);
		DrawStone(hDC, goal.x, goal.y, goal.shape, goal.color, goal.size);
		
		for (int i = 0; i < 10; i++) {
			DrawObstacle(hDC, ob[i].x, ob[i].y, obColor, cellSize, 0);
		}

		for (int i = 0; i < 5; i++) {
			DrawObstacle(hDC, chg[i].x, chg[i].y, chgCr[i], cellSize, 0);
		}

		for (int i = 0; i < 6; i++) {
			DrawObstacle(hDC, chgSizeDown[i].x, chgSizeDown[i].y, chgSizeDownCr, cellSize, shrinkStone[i]);
		}

		for (int i = 0; i < 6; i++) {
			DrawObstacle(hDC, chgSizeUp[i].x, chgSizeUp[i].y, chgSizeUpCr, cellSize, expandStone[i]);
		}

		for (int i = 0; i < 6; i++) {
			DrawStoneChg(hDC, stoneChg[i].x, stoneChg[i].y, stoneChg[i].shape, stoneChgCr, stoneChg[i].size);
		}

		if (pressM) {
			turn = 0;
		}

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}