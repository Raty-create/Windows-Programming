#include <windows.h>
#include <tchar.h>
#include <time.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"windows program 1";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int windowSize_w = 800;
int windowSize_h = 600;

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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, windowSize_w, windowSize_h, NULL, (HMENU)NULL, hInstance, NULL);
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
	TCHAR lpOut[100];
	RECT rect;

	//RECT rect;
	//GetClientRect(hWnd, &rect);

	int margin = 100;
	int quad_w = rand() % (windowSize_w / 2 - 100) + 100;
	int quad_h = rand() % (windowSize_h / 2 - 100) + 100;
	int x = rand() % (windowSize_w  - quad_w  - margin);
	int y = rand() % (windowSize_h - quad_h - margin);
	int startX = x;
	int startY = y;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		COLORREF textLineColor[20];
		for (int i = 0; i < 4; i++) {
			textLineColor[i] = RGB(rand() % 256, rand() % 256, rand() % 256);
		}
		
		SetTextColor(hDC, textLineColor[0]);
		while (x < startX + quad_w) {
			char c = rand() % 26 + 65;

			wsprintf(lpOut, L"%c", c);

			SIZE textSizeUpx;
			GetTextExtentPoint32(hDC, lpOut, wcslen(lpOut), &textSizeUpx);

			TextOut(hDC, x, y, lpOut, lstrlen(lpOut));
			x += textSizeUpx.cx;
		}
		x = startX;

		SetTextColor(hDC, textLineColor[1]);
		while (y < startY + quad_h) {
			char c = rand() % 26 + 65;

			wsprintf(lpOut, L"%c", c);

			SIZE textSizeLeftY;
			GetTextExtentPoint32(hDC, lpOut, wcslen(lpOut), &textSizeLeftY);

			rect.left = startX - textSizeLeftY.cx;
			rect.top = startY;

			TextOut(hDC, startX - textSizeLeftY.cx, y, lpOut, lstrlen(lpOut));
			y += textSizeLeftY.cy;
		}
		y = startY;

		SetTextColor(hDC, textLineColor[2]);
		while (x < startX + quad_w) {
			char c = rand() % 26 + 65;

			wsprintf(lpOut, L"%c", c);

			SIZE textSizeUnderX;
			GetTextExtentPoint32(hDC, lpOut, wcslen(lpOut), &textSizeUnderX);

			TextOut(hDC, x, startY + quad_h, lpOut, lstrlen(lpOut));
			x += textSizeUnderX.cx;
		}

		SetTextColor(hDC, textLineColor[3]);
		while (y < startY + quad_h) {
			char c = rand() % 26 + 65;

			wsprintf(lpOut, L"%c", c);

			SIZE textSizeRightY;
			GetTextExtentPoint32(hDC, lpOut, wcslen(lpOut), &textSizeRightY);

			

			TextOut(hDC, startX + quad_w + 10, y, lpOut, lstrlen(lpOut));
			y += textSizeRightY.cy;
		}
		rect.right = x + 10;
		rect.bottom = y;
		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}