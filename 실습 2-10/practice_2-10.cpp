#include <windows.h>
#include <tchar.h>
#include <time.h>

#define MAX 20
#define SIZE 20

int triCount;
POINT tri[MAX][3];
COLORREF triColor;

int sqCount;
POINT sq[MAX][4];
COLORREF sqColor;

int cirCount;
RECT circle[MAX];
COLORREF cirColor;

void MakeTri() {
	triCount = rand() % 4 + 1;
	triColor = RGB(rand() % 256, rand() % 256, rand() % 256);

	for (int i = 0; i < triCount; i++) {
		int cx = rand() % (200 - 20 - SIZE) + 20;
		int cy = rand() % (200 - 20 - SIZE) + 20 + SIZE;

		tri[i][0] = { cx, cy };
		tri[i][1] = { cx + SIZE, cy };
		tri[i][2] = { cx + SIZE / 2 , cy - SIZE };
	}
}

void MakeSq() {
	sqCount = rand() % 5 + 1;
	sqColor = RGB(rand() % 256, rand() % 256, rand() % 256);

	for (int i = 0; i < sqCount; i++) {
		int cx = rand() % (500 - 200 - SIZE) + 200;
		int cy = rand() % (500 - 200 - SIZE) + 200 + SIZE;

		sq[i][0] = { cx, cy };
		sq[i][1] = { cx + SIZE, cy };
		sq[i][2] = { cx + SIZE, cy - SIZE };
		sq[i][3] = { cx, cy - SIZE };
	}
}

void MakeCir() {
	cirCount = rand() % 4 + 1;
	cirColor = RGB(rand() % 256, rand() % 256, rand() % 256);

	for (int i = 0; i < cirCount; i++) {
		int cx = rand() % (750 - 550 - SIZE) + 550;
		int cy = rand() % (300 - 100 - SIZE) + 100;

		circle[i] = { cx, cy, cx + SIZE, cy + SIZE };
	}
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL, 0, 0, 800, 600, NULL, (HMENU)NULL, hInstance, NULL);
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
	HPEN hPen, oldPen;
	HBRUSH hBrush, oldBrush;

	COLORREF penColor = RGB(0, 0, 0);
	COLORREF bgColor = RGB(255, 255, 0);

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		MakeTri();
		MakeSq();
		MakeCir();

		break;
	case WM_KEYDOWN:
		hDC = GetDC(hWnd);

		if (wParam == '1') {
			MakeTri();
		}
		else if (wParam == '2') {
			MakeSq();
		}
		else if (wParam == '3') {
			MakeCir();
		}

		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_CHAR:
		hDC = GetDC(hWnd);

		if (wParam == VK_RETURN) {
			MakeTri();
			MakeSq();
			MakeCir();
		}

		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		hPen = CreatePen(PS_SOLID, 1, penColor);
		oldPen = (HPEN)SelectObject(hDC, hPen);

		hBrush = CreateSolidBrush(bgColor);
		oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		Rectangle(hDC, 20, 20, 200, 200);
		Rectangle(hDC, 200, 200, 500, 500);
		Rectangle(hDC, 550, 100, 750, 300);

		hBrush = CreateSolidBrush(triColor);
		oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		for (int i = 0; i < triCount; i++) {
			Polygon(hDC, tri[i], 3);
		}
		
		hBrush = CreateSolidBrush(sqColor);
		oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		for (int i = 0; i < sqCount; i++) {
			Polygon(hDC, sq[i], 4);
		}

		hBrush = CreateSolidBrush(cirColor);
		oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

		for (int i = 0; i < cirCount; i++) {
			Ellipse(hDC, circle[i].left, circle[i].top, circle[i].right, circle[i].bottom);
		}
		
		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		SelectObject(hDC, oldBrush);
		DeleteObject(hBrush);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}