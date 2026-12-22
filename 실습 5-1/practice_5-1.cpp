#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>
#include "resource.h"

int WndWidth, WndHeight;
float zoomRatio = -1.0f;
float targetZoom = -1.0f;

enum { STOP_PRESS, PRESS };

BOOL pressA = FALSE;
BOOL pressR = FALSE;
int pressNumOne = STOP_PRESS;
int pressNumTwo = STOP_PRESS;
int pressNumFour = STOP_PRESS;
int pressNumSix = STOP_PRESS;

int selectedCell = -1;

// 그리기
void DrawImg(HDC mDC, HDC imgDC, int imgWidth, int imgHeight) {
	if (pressNumTwo || pressNumFour || pressNumSix) return;

	int w = (int)(WndWidth * zoomRatio);
	int h = (int)(WndHeight * zoomRatio);

	if (pressA)
		StretchBlt(mDC, 0, 0, WndWidth, WndHeight, imgDC, 0, 0, imgWidth, imgHeight, SRCCOPY);
	else
		StretchBlt(mDC, 0, 0, w, h, imgDC, 0, 0, imgWidth, imgHeight, SRCCOPY);
}

void DrawImgOne(HDC mDC, int imgWidth, int imgHeight) {
	if (!pressNumOne) return;

	BitBlt(mDC, 0, 0, imgWidth, imgHeight, mDC, 0, 0, SRCCOPY);
}

void DrawImgTwo(HDC mDC, HDC imgDC, int imgWidth, int imgHeight) {
	if (!pressNumTwo) return;
	
	for (int c = 0; c < 2; c++) {
		int cell = c;
		DWORD rop = (pressR && selectedCell == cell) ? NOTSRCCOPY : SRCCOPY;
		StretchBlt(mDC, c * WndWidth / 2, 0, WndWidth / 2, WndHeight, imgDC, 0, 0, imgWidth, imgHeight, rop);
	}
}

void DrawImgFour(HDC mDC, HDC imgDC, int imgWidth, int imgHeight) {
	if (!pressNumFour) return;

	for (int r = 0; r < 2; r++) {
		for (int c = 0; c < 2; c++) {
			int cell = 2 * r + c;
			DWORD rop = (pressR && selectedCell == cell) ? NOTSRCCOPY : SRCCOPY;
			StretchBlt(mDC, c * WndWidth / 2, r * WndHeight / 2, WndWidth / 2, WndHeight / 2, imgDC, 0, 0, imgWidth, imgHeight, rop);
		}
	}
}

void DrawImgSix(HDC mDC, HDC imgDC, int imgWidth, int imgHeight) {
	if (!pressNumSix) return;

	for (int r = 0; r < 2; r++) {
		for (int c = 0; c < 3; c++) {
			int cell = 3 * r + c;
			DWORD rop = (pressR && selectedCell == cell) ? NOTSRCCOPY : SRCCOPY;
			StretchBlt(mDC, c * WndWidth / 3, r * WndHeight / 2, WndWidth / 3, WndHeight / 2, imgDC, 0, 0, imgWidth, imgHeight, rop);
		}
	}
}

void DrawSelectedCell(HDC mDC, int selectedCell, int cols, int rows) {
	if (selectedCell < 0) return;

	int cellWidth = WndWidth / cols;
	int cellHeight = WndHeight / rows;

	int col = selectedCell % cols;
	int row = selectedCell / cols;

	int left = col * cellWidth;
	int top = row * cellHeight;
	int right = left + cellWidth;
	int bottom = top + cellHeight;

	HPEN hPen = CreatePen(PS_SOLID, 5, RGB(255, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(mDC, hPen);
	HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, GetStockObject(NULL_BRUSH));

	Rectangle(mDC, left, top, right, bottom);

	SelectObject(mDC, oldPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hPen);
}

// 기능
void ZoomInImg() {
	targetZoom += 0.05f;

	if (targetZoom > 1.0f) targetZoom = 1.0f;
}

void ZoomOutImg() {
	targetZoom -= 0.05f;

	if (targetZoom < 0.1f) targetZoom = 0.1f;
}

void CheckSelectedCell(int mx, int my) {
	pressR = FALSE;

	if (pressNumTwo) {
		int col = mx / (WndWidth / 2);
		selectedCell = col;
	}
	else if (pressNumFour) {
		int col = mx / (WndWidth / 2);
		int row = my / (WndHeight / 2);
		selectedCell = 2 * row + col;
	}
	else if (pressNumSix) {
		int col = mx / (WndWidth / 3);
		int row = my / (WndHeight / 2);
		selectedCell = 3 * row + col;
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
	HDC hDC, mDC, imgDC;
	static BITMAP bmp;
	static HBITMAP hBitmap;
	HBITMAP  mBitmap, oldBitmap;

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	switch (uMsg) {
	case WM_CREATE:
		hBitmap = (HBITMAP)LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP1));
		GetObject(hBitmap, sizeof(BITMAP), &bmp);

		zoomRatio = min((float)800 / WndWidth, (float)450 / WndHeight);
		targetZoom = zoomRatio;
		SetTimer(hWnd, 1, 16, NULL);

		break;
	case WM_TIMER:
		if (fabsf(zoomRatio - targetZoom) > 0.001f)
			zoomRatio += (targetZoom - zoomRatio) * 0.07f;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONDOWN:
		CheckSelectedCell((LOWORD(lParam)), HIWORD(lParam));

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam == 'a' || wParam == 'A')
			pressA = !pressA;
		else if (wParam == '=')
			ZoomInImg();
		else if (wParam == '-')
			ZoomOutImg();
		else if (wParam == '1') {
			pressNumOne = PRESS;

			pressNumTwo = STOP_PRESS;
			pressNumFour = STOP_PRESS;
			pressNumSix = STOP_PRESS;
			pressR = FALSE;
			selectedCell = -1;
		}
		else if (wParam == '2') {
			pressNumTwo = PRESS;

			pressNumOne = STOP_PRESS;
			pressNumFour = STOP_PRESS;
			pressNumSix = STOP_PRESS;
			pressR = FALSE;
			selectedCell = -1;
		}
		else if (wParam == '4') {
			pressNumFour = PRESS;

			pressNumOne = STOP_PRESS;
			pressNumTwo = STOP_PRESS;
			pressNumSix = STOP_PRESS;
			pressR = FALSE;
			selectedCell = -1;
		}
		else if (wParam == '6') {
			pressNumSix = PRESS;

			pressNumOne = STOP_PRESS;
			pressNumTwo = STOP_PRESS;
			pressNumFour = STOP_PRESS;
			pressR = FALSE;
			selectedCell = -1;
		}
		else if (wParam == 'r' || wParam == 'R')
			pressR = !pressR;
		else if (wParam == 'q' || wParam == 'Q')
			DestroyWindow(hWnd);
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);

		mBitmap = CreateCompatibleBitmap(hDC, WndWidth, WndHeight);
		oldBitmap = (HBITMAP)SelectObject(mDC, mBitmap);

		imgDC = CreateCompatibleDC(hDC);
		SelectObject(imgDC, hBitmap);

		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		DrawImg(mDC, imgDC, bmp.bmWidth, bmp.bmHeight);
		DrawImgOne(mDC, bmp.bmWidth, bmp.bmHeight);
		DrawImgTwo(mDC, imgDC, bmp.bmWidth, bmp.bmHeight);
		DrawImgFour(mDC, imgDC, bmp.bmWidth, bmp.bmHeight);
		DrawImgSix(mDC, imgDC, bmp.bmWidth, bmp.bmHeight);

		if (pressNumTwo) DrawSelectedCell(mDC, selectedCell, 2, 1);
		else if (pressNumFour) DrawSelectedCell(mDC, selectedCell, 2, 2);
		else if (pressNumSix) DrawSelectedCell(mDC, selectedCell, 3, 2);

		BitBlt(hDC, 0, 0, WndWidth, WndHeight, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldBitmap);
		DeleteObject(mBitmap);
		DeleteDC(mDC);
		DeleteDC(imgDC);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		DeleteObject(hBitmap);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}