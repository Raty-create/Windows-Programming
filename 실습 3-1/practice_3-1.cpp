#include <windows.h>
#include <tchar.h>
#include <time.h>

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
	HDC hDC, mDC;
	HBITMAP hBitmap;
	
	HPEN hPen, oldPen;
	HBRUSH hBrush, oldBrush;

	RECT rt;
	GetClientRect(hWnd, &rt);

	static float px = 0.5f;
	static float py = 0.5f;
	static int turn = 1;
	static int turnX = 1;
	static int turnY = 1;
	static float speed = 0.01f;

	int x, y;

	static int size = 80;

	static BOOL CLICK = FALSE;
	static int shape = 0;


	static COLORREF rtCr;
	static COLORREF cirCr;
	static COLORREF triCr;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		rtCr = RGB(rand() % 256, rand() % 256, rand() % 256);
		cirCr = RGB(rand() % 256, rand() % 256, rand() % 256);
		triCr = RGB(rand() % 256, rand() % 256, rand() % 256);
		break;
	case WM_LBUTTONDOWN:
		CLICK = TRUE;
		px = (float)LOWORD(lParam) / rt.right;
		py = (float)HIWORD(lParam) / rt.bottom;

		rtCr = RGB(rand() % 256, rand() % 256, rand() % 256);
		cirCr = RGB(rand() % 256, rand() % 256, rand() % 256);
		triCr = RGB(rand() % 256, rand() % 256, rand() % 256);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_KEYDOWN:
		if (wParam == VK_OEM_PLUS) {
			speed += 0.005f;
			if (speed > 0.1f)
				speed = 0.1f;
		}
		else if (wParam == VK_OEM_MINUS) {
			speed -= 0.005f;
			if (speed < 0.003f)
				speed = 0.003f;
		}
		break;
	case WM_CHAR:
		if (wParam == 'r' || wParam == 'R') {
			shape = 0;
		}
		else if (wParam == 'e' || wParam == 'E') {
			shape = 1;
		}
		else if (wParam == 't' || wParam == 'T') {
			shape = 2;
		}
		else if (wParam == 'h' || wParam == 'H') {
			KillTimer(hWnd, 2);
			KillTimer(hWnd, 3);
			SetTimer(hWnd, 1, 70, NULL);
		}
		else if (wParam == 'v' || wParam == 'V') {
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 3);
			SetTimer(hWnd, 2, 70, NULL);
		}
		else if (wParam == 's' || wParam == 'S') {
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 2);
			SetTimer(hWnd, 3, 70, NULL);
		}
		else if (wParam == 'p' || wParam == 'P') {
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 2);
			KillTimer(hWnd, 3);
		}
		else if (wParam == 'q' || wParam == 'Q')
			PostQuitMessage(0);
		break;
	case WM_TIMER:
		if (wParam == 1) {
			px += turn * speed;

			if (px >= 1.0f) {
				px = 1.0f;
				py += 0.11f;
				turn = -1;
			}
			else if (px <= 0.0f) {
				px = 0.0f;
				py += 0.11f;
				turn = 1;
			}

			if (py >= 1.0f) {
				px = 0.0f;
				py = 0.06f;
				turn = 1;
			}
		}
		else if (wParam == 2) {
			py += turn * speed;

			if (py >= 1.0f) {
				px += 0.08f;
				py = 1.0f;
				turn = -1;
			}
			else if (py <= 0.0f) {
				px += 0.08f;
				py = 0.0f;
				turn = 1;
			}

			if (px >= 1.0f) {
				px = 0.04f;
				py = 0.06f;
				turn = 1;
			}
		}
		else if (wParam == 3) {
			px += turnX * speed;
			py += turnY * speed;

			if (px >= 1.0f) {
				px = 1.0f;
				turnX *= -1;
			}
			else if (px <= 0.0f) {
				px = 0.0f;
				turnX *= -1;
			}

			if (py >= 1.0f) {
				py = 1.0f;
				turnY *= -1;
			}
			else if (py <= 0.0f) {
				py = 0.0f;
				turnY *= -1;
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

		x = (int)(px * rt.right);
		y = (int)(py * rt.bottom);

		if (CLICK && shape == 0) {
			hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
			oldPen = (HPEN)SelectObject(mDC, hPen);
			hBrush = CreateSolidBrush(rtCr);
			oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

			Rectangle(mDC, x - size / 2, y - size / 2, x + size / 2, y + size / 2);

			SelectObject(mDC, oldPen);
			DeleteObject(hPen);
			SelectObject(mDC, oldBrush);
			DeleteObject(hBrush);
		}
		else if (CLICK && shape == 1) {
			hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
			oldPen = (HPEN)SelectObject(mDC, hPen);
			hBrush = CreateSolidBrush(cirCr);
			oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

			Ellipse(mDC, x - size / 2, y - size / 2, x + size / 2, y + size / 2);

			SelectObject(mDC, oldPen);
			DeleteObject(hPen);
			SelectObject(mDC, oldBrush);
			DeleteObject(hBrush);
		}
		else if (CLICK && shape == 2) {
			hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
			oldPen = (HPEN)SelectObject(mDC, hPen);
			hBrush = CreateSolidBrush(triCr);
			oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

			POINT tri[3] = { {x, y - size / 2}, {x - size / 2, y + size / 2}, {x + size / 2, y + size / 2} };
			Polygon(mDC, tri, 3);

			SelectObject(mDC, oldPen);
			DeleteObject(hPen);
			SelectObject(mDC, oldBrush);
			DeleteObject(hBrush);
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