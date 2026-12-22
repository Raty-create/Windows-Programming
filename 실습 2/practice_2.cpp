#include <windows.h>
#include <tchar.h>
#include <time.h>

int OVERLAP(RECT a, RECT b) {
	if (a.left > b.right || a.top > b.bottom || a.right < b.left || a.bottom < b.top)
		return 0;
	return 1;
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 800, 600, NULL, (HMENU)NULL, hInstance, NULL);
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
	int size_w = 800;
	int size_h = 600;
	WCHAR lpOut[100];
	RECT rects[16];
	int count = 0;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		wsprintf(lpOut, L"0: (%d, %d)", size_w / 2, size_h / 2);

		SIZE textSize;
		GetTextExtentPoint32(hDC, lpOut, wcslen(lpOut), &textSize);

		rects[0].left = size_w / 2;
		rects[0].top = size_h / 2;
		rects[0].right = rects[0].left + textSize.cx;
		rects[0].bottom = rects[0].top + textSize.cy;
		TextOut(hDC, rects[0].left, rects[0].top, lpOut, wcslen(lpOut));

		count = 1;
		
		for (int i = 1; i <= 15; i++) {
			RECT newrect;
			int x, y;
			int overlap;

			do {
				overlap = 0;

				x = rand() % (size_w - 100);
				y = rand() % (size_h - 30);

				wsprintf(lpOut, L"%d: (%d, %d)", i, x, y);

				GetTextExtentPoint32(hDC, lpOut, wcslen(lpOut), &textSize);

				newrect.left = x;
				newrect.top = y;
				newrect.right = x + textSize.cx;
				newrect.bottom = y + textSize.cy;

				for (int j = 0; j < count; j++) {
					if (OVERLAP(rects[j], newrect)) {
						overlap = 1;
						break;
					}
				}
			} while (overlap != 0);

			rects[count++] = newrect;

			TextOut(hDC, x, y, lpOut, wcslen(lpOut));
		}
		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}