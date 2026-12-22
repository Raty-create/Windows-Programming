#include <windows.h>
#include <tchar.h>
#include <time.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"windows program 1";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int size_w = 800;
int size_h = 600;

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
	WCHAR lpOut[100];
	int midY = size_h / 2;

	int n = rand() % 9 + 2;
	int colWidth = size_w / n;

	int lineW = 10;
	int lineH = 20;

	int num = rand();

	COLORREF danColor[20];
	for (int d = 2; d <= n + 1; d++) {
		danColor[d] = RGB(rand() % 256, rand() % 256, rand() % 256);
	}

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		wsprintf(lpOut, L"가로 등분: %d", n);
		TextOut(hDC, 10, 10, lpOut, lstrlen(lpOut));

		for (int i = 0; i < n; i++) {
				int left = i * colWidth + 10;

				int dan_top = 2 + i;
				int y = 40;

				if (dan_top == n) {
					for (int j = 1; j <= 9; j++) {
						wsprintf(lpOut, L"%dx%d=%d", dan_top, j, dan_top * j);

						int R = rand() % 256;
						int G = rand() % 256;
						int B = rand() % 256;

						COLORREF textColorRand = RGB(R, G, B);
						SetTextColor(hDC, textColorRand);

						TextOut(hDC, left, y, lpOut, lstrlen(lpOut));
						left += lineW;
						y += lineH;
					}
				
				}

		}

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}