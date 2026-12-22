#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>

typedef struct {
	int type;
	int x, y;
	int color;
	int size;
} DIAGRAM;

int WndWidth, WndHeight, cellSize;

void DrawCir(HDC hDC, int gx, int gy, COLORREF color, int size, int isSelected) {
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

	if (isSelected) {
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
}

void DrawTri(HDC hDC, int gx, int gy, COLORREF color, int size, int isSelected) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	POINT triangle[3] = { {cx, cy - s},{cx - s, cy + s},{cx + s, cy + s} };
	Polygon(hDC, triangle, 3);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);

	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

	if (isSelected) {
		HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

		HBRUSH hBrush = CreateSolidBrush(color);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		POINT triangle[3] = { {cx, cy - s},{cx - s, cy + s},{cx + s, cy + s} };
		Polygon(hDC, triangle, 3);

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		SelectObject(hDC, oldBrush);
		DeleteObject(hBrush);
	}
}

void DrawRect(HDC hDC, int gx, int gy, COLORREF color, int size, int isSelected) {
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

	if (isSelected) {
		HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

		HBRUSH hBrush = CreateSolidBrush(color);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		Rectangle(hDC, cx - s, cy - s, cx + s, cy + s);

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		SelectObject(hDC, oldBrush);
		DeleteObject(hBrush);
	}
}

void DrawCirChange(HDC hDC, int gx, int gy, COLORREF color, int size, int isSelected) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	POINT rhombus[4] = { {cx, cy - s}, {cx - s, cy}, {cx, cy + s}, {cx + s, cy} };
	Polygon(hDC, rhombus, 4);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);

	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

	if (isSelected) {
		HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

		HBRUSH hBrush = CreateSolidBrush(color);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		POINT rhombus[4] = { {cx, cy - s}, {cx - s, cy}, {cx, cy + s}, {cx + s, cy} };
		Polygon(hDC, rhombus, 4);

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		SelectObject(hDC, oldBrush);
		DeleteObject(hBrush);
	}
}

void DrawTriChange(HDC hDC, int gx, int gy, COLORREF color, int size, int isSelected) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	Pie(hDC, cx - s, cy - s, cx + s, cy + s, cx, cy - s, cx + s, cy);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);

	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

	if (isSelected) {
		HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

		HBRUSH hBrush = CreateSolidBrush(color);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		Pie(hDC, cx - s, cy - s, cx + s, cy + s, cx, cy - s, cx + s, cy);

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		SelectObject(hDC, oldBrush);
		DeleteObject(hBrush);
	}
}

void DrawRectChange(HDC hDC, int gx, int gy, POINT pentagon[], COLORREF color, int size, int isSelected) {
	int cx = gx * cellSize + cellSize / 2;
	int cy = gy * cellSize + cellSize / 2;

	int s = (cellSize / 2) * size / 100;

	HPEN hPen = CreatePen(PS_SOLID, 1, color);
	HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	for (int i = 0; i < 5; i++) {
		double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

		pentagon[i].x = cx + (int)(cos(angle) * s);
		pentagon[i].y = cy + (int)(sin(angle) * s);
	}

	Polygon(hDC, pentagon, 5);

	SelectObject(hDC, oldPen);
	DeleteObject(hPen);

	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);

	if (isSelected) {
		HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(hDC, hPen);

		HBRUSH hBrush = CreateSolidBrush(color);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		for (int i = 0; i < 5; i++) {
			double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

			pentagon[i].x = cx + (int)(cos(angle) * s);
			pentagon[i].y = cy + (int)(sin(angle) * s);
		}

		Polygon(hDC, pentagon, 5);

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		SelectObject(hDC, oldBrush);
		DeleteObject(hBrush);
	}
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
	HDC hDC;

	POINT RectChgPtg[5];

	static BOOL pressC = FALSE;

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	cellSize = min(WndWidth, WndHeight) / 40;

	static DIAGRAM diagram[10];
	static int diagCount = 0;

	static int newX, newY;
	static int overlap;

	static int selected = -1;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		static COLORREF cirColor = RGB(rand() % 256, rand() % 256, rand() % 256);
		
		static COLORREF triColor;

		do {
			overlap = 0;
			triColor = RGB(rand() % 256, rand() % 256, rand() % 256);

			if (triColor == cirColor) {
				overlap = 1;
			} 
		} while (overlap == 1);

		static COLORREF rectColor;

		do {
			overlap = 0;
			rectColor = RGB(rand() % 256, rand() % 256, rand() % 256);

			if (rectColor == cirColor || rectColor == triColor) {
				overlap = 1;
			}
		} while (overlap == 1);

		static COLORREF rhombus = RGB(rand() % 256, rand() % 256, rand() % 256);
		static COLORREF sectorForm = RGB(rand() % 256, rand() % 256, rand() % 256);
		static COLORREF pentagon = RGB(rand() % 256, rand() % 256, rand() % 256);

		break;
	case WM_CHAR:
		hDC = GetDC(hWnd);

		if (wParam == 'e') {
			do {
				overlap = 0;
				newX = rand() % 40;
				newY = rand() % 40;

				for (int i = 0; i < diagCount; i++) {
					if (newX == diagram[i].x && newY == diagram[i].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);

			if (diagCount == 10) {
				for (int i = 0; i < diagCount - 1; i++) {
					diagram[i] = diagram[i + 1];
				}
				diagCount = 9;
			}
			diagram[diagCount].type = 0;
			diagram[diagCount].x = newX;
			diagram[diagCount].y = newY;
			diagram[diagCount].size = 90;
			diagCount++;

		}
		else if (wParam == 't') {
			do {
				overlap = 0;
				newX = rand() % 40;
				newY = rand() % 40;

				for (int i = 0; i < diagCount; i++) {
					if (newX == diagram[i].x && newY == diagram[i].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);

			if (diagCount == 10) {
				for (int i = 0; i < diagCount - 1; i++) {
					diagram[i] = diagram[i + 1];
				}
				diagCount = 9;
			}
			diagram[diagCount].type = 1;
			diagram[diagCount].x = newX;
			diagram[diagCount].y = newY;
			diagram[diagCount].size = 90;
			diagCount++;

		}
		else if (wParam == 'r') {
			do {
				overlap = 0;
				newX = rand() % 40;
				newY = rand() % 40;

				for (int i = 0; i < diagCount; i++) {
					if (newX == diagram[i].x && newY == diagram[i].y) {
						overlap = 1;
						break;
					}
				}
			} while (overlap == 1);

			if (diagCount == 10) {
				for (int i = 0; i < diagCount - 1; i++) {
					diagram[i] = diagram[i + 1];
				}
				diagCount = 9;
			}
			diagram[diagCount].type = 2;
			diagram[diagCount].x = newX;
			diagram[diagCount].y = newY;
			diagram[diagCount].size = 90;
			diagCount++;

		}
		else if (wParam >= '1' && wParam <= '9') {
			int idx = wParam - '1';

			if (idx < diagCount) {
				if (selected == idx) {
					selected = -1;
				}
				else {
					selected = idx;
				}
			}
		}
		else if (wParam == 'c') {
			pressC = !pressC;
		}
		else if (wParam == 'd') {
			if (selected != -1) {
				for (int i = selected; i < diagCount - 1; i++) {
					diagram[i] = diagram[i + 1];
				}
				selected = -1;
				diagCount--;
			}
		}
		else if (wParam == 'p') {
			diagCount = 0;
			selected = -1;
			pressC = FALSE;
		}
		else if (wParam == 'q') {
			PostQuitMessage(0);
		}
		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_KEYDOWN:
		if (wParam == VK_LEFT) {
			for (int i = 0; i < diagCount; i++) {
				if (selected == i) {
					diagram[i].x--;
					if (diagram[i].x < 0) {
						diagram[i].x = 39;
					}
				}
			}
		}

		if (wParam == VK_RIGHT) {
			for (int i = 0; i < diagCount; i++) {
				if (selected == i) {
					diagram[i].x++;
					if (diagram[i].x > 39) {
						diagram[i].x = 0;
					}
				}
			}
		}

		if (wParam == VK_UP) {
			for (int i = 0; i < diagCount; i++) {
				if (selected == i) {
					diagram[i].y--;
					if (diagram[i].y < 0) {
						diagram[i].y = 39;
					}
				}
			}
		}

		if (wParam == VK_DOWN) {
			for (int i = 0; i < diagCount; i++) {
				if (selected == i) {
					diagram[i].y++;
					if (diagram[i].y > 39) {
						diagram[i].y = 0;
					}
				}
			}
		}

		if (wParam == VK_OEM_PLUS) {
			for (int i = 0; i < diagCount; i++) {
				if (selected == i) {
					if (diagram[i].size <= 300)
					diagram[i].size += 100;
				}
			}
		}

		if (wParam == VK_OEM_MINUS) {
			for (int i = 0; i < diagCount; i++) {
				if (selected == i) {
					if (diagram[i].size >= 100)
						diagram[i].size -= 100;
				}
			}
		}
		InvalidateRect(hWnd, NULL, true);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		for (int y = 0; y < 40; y++) {
			for (int x = 0; x < 40; x++) {
				Rectangle(hDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);
			}
		}
		
		for (int i = 0; i < diagCount; i++) {
			if (selected == i)
				continue;

			if (diagram[i].type == 0) {
				if (pressC)
					DrawCirChange(hDC, diagram[i].x, diagram[i].y, cirColor, diagram[i].size, 0);
				else
					DrawCir(hDC, diagram[i].x, diagram[i].y, cirColor, diagram[i].size, 0);
			}
			else if (diagram[i].type == 1) {
				if (pressC)
					DrawTriChange(hDC, diagram[i].x, diagram[i].y, triColor, diagram[i].size, 0);
				else
					DrawTri(hDC, diagram[i].x, diagram[i].y, triColor, diagram[i].size, 0);
			}
			else if (diagram[i].type == 2)
				if (pressC)
					DrawRectChange(hDC, diagram[i].x, diagram[i].y, RectChgPtg, rectColor, diagram[i].size, 0);
				else
					DrawRect(hDC, diagram[i].x, diagram[i].y, rectColor, diagram[i].size, 0);
		}

		if (selected != -1) {
			int i = selected;

			if (diagram[i].type == 0) {
				if (pressC)
					DrawCirChange(hDC, diagram[i].x, diagram[i].y, cirColor, diagram[i].size, 1);
				else
					DrawCir(hDC, diagram[i].x, diagram[i].y, cirColor, diagram[i].size, 1);
			}
			else if (diagram[i].type == 1) {
				if (pressC)
					DrawTriChange(hDC, diagram[i].x, diagram[i].y, triColor, diagram[i].size, 1);
				else
					DrawTri(hDC, diagram[i].x, diagram[i].y, triColor, diagram[i].size, 1);
			}
			else if (diagram[i].type == 2)
				if (pressC)
					DrawRectChange(hDC, diagram[i].x, diagram[i].y, RectChgPtg, rectColor, diagram[i].size, 1);
				else
					DrawRect(hDC, diagram[i].x, diagram[i].y, rectColor, diagram[i].size, 1);
		}

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}