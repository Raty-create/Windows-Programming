/*#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>

RECT center = {
	1024 / 3, 768 / 3, 1024 / 3 * 2, 768 / 3 * 2
};

int cx = (center.left + center.right) / 2;
int cy = (center.top + center.bottom) / 2;

int cirSize = 80;
int offset = 300;

int hgSize = 80;
int hgUpSize = 350;
int hgDownSize = 150;

RECT circle;
COLORREF cirColor;

POINT hourglassUp[3];
POINT hourglassDown[3];
COLORREF hgColor;
POINT tempUp[3];
POINT tempDown[3];

POINT pentagon[5];
COLORREF ptgColor;
POINT tempPtg[5];

RECT pie;
COLORREF pieColor;

void MakeCir() {
	cirColor = RGB(100, 100, 255);
	
	circle.left = cx - offset - cirSize;
	circle.top = cy - cirSize;
	circle.right = cx - offset + cirSize;
	circle.bottom = cy + cirSize;

	circle = { circle.left, circle.top, circle.right, circle.bottom };
}

void MakeHgUp() {
	hgColor = RGB(255, 100, 100);

	hourglassUp[0] = { cx, cy - offset + 50 };
	hourglassUp[1] = { cx - hgSize, cy - hgUpSize };
	hourglassUp[2] = { cx + hgSize, cy - hgUpSize };
}

void MakeHgDown() {
	hgColor = RGB(255, 100, 100);

	hourglassDown[0] = { cx, cy - offset + 50 };
	hourglassDown[1] = { cx - hgSize, cy - hgDownSize };
	hourglassDown[2] = { cx + hgSize, cy - hgDownSize };
}

void MakePentagon() {
	ptgColor = RGB(255, 255, 0);

	int size = 100;

	for (int i = 0; i < 5; i++) {
		double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

		pentagon[i].x = cx + (int)(cos(angle) * size) + offset;
		pentagon[i].y = cy + (int)(sin(angle) * size);
	}
}

void MakePie() {
	pieColor = RGB(0, 255, 0);

	pie.left = cx - hgSize;
	pie.top = cy + offset - 150;
	pie.right = cx + hgSize;
	pie.bottom = cy + offset;

	pie = { pie.left, pie.top, pie.right, pie.bottom };
	int pieWidth = pie.right - pie.left;
	int pieHeigt = pie.bottom - pie.top;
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL, 0, 0, 1024, 850, NULL, (HMENU)NULL, hInstance, NULL);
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

	COLORREF penColor = RGB(0, 0, 255);

	static BOOL pressC = FALSE;
	static BOOL pressS = FALSE;
	static BOOL pressP = FALSE;
	static BOOL pressE = FALSE;

	static BOOL showCenter = FALSE;

	static int posCir = 0;
	static int posHg = 1;
	static int posPtg = 2;
	static int posPie = 3;

	int cirX, cirY;
	int hgX, hgY;
	int ptgX, ptgY;
	int pieX, pieY;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		
		MakeCir();
		MakeHgUp();
		MakeHgDown();
		MakePentagon();
		MakePie();

		break;
	case WM_KEYDOWN:
		if (wParam == 'c' || wParam == 'C') {
			pressC = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 's' || wParam == 'S') {
			pressS = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'p' || wParam == 'P') {
			pressP = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'e' || wParam == 'E') {
			pressE = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_LEFT) {
			posCir = (posCir + 1) % 4;
			posHg = (posHg + 1) % 4;
			posPtg = (posPtg + 1) % 4;
			posPie = (posPie + 1) % 4;
			
			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_RIGHT) {
			posCir = (posCir + 3) % 4;
			posHg = (posHg + 3) % 4;
			posPtg = (posPtg + 3) % 4;
			posPie = (posPie + 3) % 4;

			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_UP) {
			if (posCir == 1) {
				posCir = 3;
			}
			else if (posCir == 3) {
				posCir = 1;
			}

			if (posHg == 1) {
				posHg = 3;
			}
			else if (posHg == 3) {
				posHg = 1;
			}

			if (posPtg == 1) {
				posPtg = 3;
			}
			else if (posPtg == 3) {
				posPtg = 1;
			}

			if (posPie == 1) {
				posPie = 3;
			}
			else if (posPie == 3) {
				posPie = 1;
			}

			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		break;
	case WM_KEYUP:
		if (wParam == 'c' || wParam == 'C') {
			pressC = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 's' || wParam == 'S') {
			pressS = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'p' || wParam == 'P') {
			pressP = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'e' || wParam == 'E') {
			pressE = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		break;
	case WM_CHAR:
		hDC = GetDC(hWnd);

		if (wParam == 'q') {
			PostQuitMessage(0);
		}
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		switch (posCir) {
		case 0: cirX = cx - offset; cirY = cy; break;
		case 1: cirX = cx; cirY = cy - offset + 50; break;
		case 2: cirX = cx + offset; cirY = cy; break;
		case 3: cirX = cx; cirY = cy + offset - 50; break;
		}
		switch (posHg) {
		case 0: hgX = cx - offset; hgY = cy - 50; break;
		case 1: hgX = cx; hgY = cy - offset; break;
		case 2: hgX = cx + offset; hgY = cy - 50; break;
		case 3: hgX = cx; hgY = cy + offset - 100; break;
		}
		switch (posPtg) {
		case 0: ptgX = cx - offset; ptgY = cy; break;
		case 1: ptgX = cx; ptgY = cy - offset + 50; break;
		case 2: ptgX = cx + offset; ptgY = cy; break;
		case 3: ptgX = cx; ptgY = cy + offset - 50; break;
		}
		switch (posPie) {
		case 0: pieX = cx - offset; pieY = cy + 70; break;
		case 1: pieX = cx; pieY = cy - offset + 150; break;
		case 2: pieX = cx + offset; pieY = cy + 70; break;
		case 3: pieX = cx; pieY = cy + offset; break;
		}

		hPen = CreatePen(PS_SOLID, 3, penColor);
		oldPen = (HPEN)SelectObject(hDC, hPen);

		Rectangle(hDC, center.left, center.top, center.right, center.bottom);
		
		if (pressC) {
			COLORREF cirColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(cirColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Ellipse(hDC, cirX - cirSize, cirY - cirSize, cirX + cirSize, cirY + cirSize);
			Ellipse(hDC, cx - cirSize - 50, cy - cirSize, cx + cirSize + 50, cy + cirSize);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			hBrush = CreateSolidBrush(cirColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Ellipse(hDC, cirX - cirSize, cirY - cirSize, cirX + cirSize, cirY + cirSize);

			if (showCenter && posCir == 1) {
				Ellipse(hDC, cx - cirSize, cy - cirSize, cx + cirSize, cy + cirSize);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		if (pressS) {
			COLORREF hgColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(hgColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			for (int i = 0; i < 3; i++) {
				tempUp[i].x = hourglassUp[i].x + (hgX - cx);
				tempUp[i].y = hourglassUp[i].y + (hgY - cy + 305);
			}

			for (int i = 0; i < 3; i++) {
				tempDown[i].x = hourglassDown[i].x + (hgX - cx);
				tempDown[i].y = hourglassDown[i].y + (hgY - 80);
			}

			Polygon(hDC, tempUp, 3);
			Polygon(hDC, tempDown, 3);

			POINT hourglassLeft[3] = { {cx, cy}, {cx - 100, cy + hgSize}, {cx - 100, cy - hgSize} };
			Polygon(hDC, hourglassLeft, 3);

			POINT hourglassRight[3] = { {cx, cy}, {cx + 100, cy + hgSize}, {cx + 100, cy - hgSize} };
			Polygon(hDC, hourglassRight, 3);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			hBrush = CreateSolidBrush(hgColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			for (int i = 0; i < 3; i++) {
				tempUp[i].x = hourglassUp[i].x + (hgX - cx);
				tempUp[i].y = hourglassUp[i].y + (hgY - cy + 305);
			}

			for (int i = 0; i < 3; i++) {
				tempDown[i].x = hourglassDown[i].x + (hgX - cx);
				tempDown[i].y = hourglassDown[i].y + (hgY - 80);
			}

			Polygon(hDC, tempUp, 3);
			Polygon(hDC, tempDown, 3);

			if (showCenter && posHg == 1) {
				POINT centerUp[3];
				POINT centerDown[3];

				for (int i = 0; i < 3; i++) {
					centerUp[i].x = hourglassUp[i].x;
					centerUp[i].y = hourglassUp[i].y + offset - 50;

					centerDown[i].x = hourglassDown[i].x;
					centerDown[i].y = hourglassDown[i].y + offset - 50;
				}

				Polygon(hDC, centerUp, 3);
				Polygon(hDC, centerDown, 3);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		if (pressP) {
			COLORREF ptgColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(ptgColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int tempSize = 100;

			for (int i = 0; i < 5; i++) {
				double tempAngle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

				tempPtg[i].x = cx + (int)(cos(tempAngle) * tempSize) + ptgX - cx;
				tempPtg[i].y = cy + (int)(sin(tempAngle) * tempSize) + ptgY - cy;
			}

			Polygon(hDC, tempPtg, 5);

			POINT pentagonTurn[5];

			int sizeTurn = 100;

			for (int i = 0; i < 5; i++) {
				double angleTurn = (2 * 3.14159 / 5) * i - 3.14159 / 2 * 3;

				pentagonTurn[i].x = cx + (int)(cos(angleTurn) * sizeTurn);
				pentagonTurn[i].y = cy + (int)(sin(angleTurn) * sizeTurn);
			}

			Polygon(hDC, pentagonTurn, 5);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			hBrush = CreateSolidBrush(ptgColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int tempSize = 100;

			for (int i = 0; i < 5; i++) {
				double tempAngle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

				tempPtg[i].x = cx + (int)(cos(tempAngle) * tempSize) + ptgX - cx;
				tempPtg[i].y = cy + (int)(sin(tempAngle) * tempSize) + ptgY - cy;
			}

			Polygon(hDC, tempPtg, 5);

			if (showCenter && posPtg == 1) {
				int size = 100;

				for (int i = 0; i < 5; i++) {
					double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

					pentagon[i].x = cx + (int)(cos(angle) * size);
					pentagon[i].y = cy + (int)(sin(angle) * size);
				}

				Polygon(hDC, pentagon, 5);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		if (pressE) {
			COLORREF pieColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(pieColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Pie(hDC, pieX - hgSize, pieY - 150, pieX + hgSize, pieY, pieX, pieY - 150, pieX + hgSize, pieY - 75);

			Pie(hDC, pie.left, cy - 85, pie.right, cy + 85, cx + 100, cy, cx, cy - 150);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			hBrush = CreateSolidBrush(pieColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Pie(hDC, pieX - hgSize, pieY - 150, pieX + hgSize, pieY, pieX, pieY - 150, pieX + hgSize, pieY - 75);

			if (showCenter && posPie == 1) {
				Pie(hDC, pie.left, cy - 80, pie.right, cy + 80, cx, cy - 150, cx + 100, cy);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}*/








#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>

RECT center = {
	1024 / 3, 768 / 3, 1024 / 3 * 2, 768 / 3 * 2
};

int cx = (center.left + center.right) / 2;
int cy = (center.top + center.bottom) / 2;

int cirSize = 80;
int offset = 300;

int hgSize = 80;
int hgUpSize = 350;
int hgDownSize = 150;

RECT circle;
COLORREF cirColor;

POINT hourglassUp[3];
POINT hourglassDown[3];
COLORREF hgColor;
POINT tempUp[3];
POINT tempDown[3];

POINT pentagon[5];
COLORREF ptgColor;
POINT tempPtg[5];

RECT pie;
COLORREF pieColor;

void MakeCir() {
	cirColor = RGB(100, 100, 255);

	circle.left = cx - offset - cirSize;
	circle.top = cy - cirSize;
	circle.right = cx - offset + cirSize;
	circle.bottom = cy + cirSize;

	circle = { circle.left, circle.top, circle.right, circle.bottom };
}

void MakeHgUp() {
	hgColor = RGB(255, 100, 100);

	hourglassUp[0] = { cx, cy - offset + 50 };
	hourglassUp[1] = { cx - hgSize, cy - hgUpSize };
	hourglassUp[2] = { cx + hgSize, cy - hgUpSize };
}

void MakeHgDown() {
	hgColor = RGB(255, 100, 100);

	hourglassDown[0] = { cx, cy - offset + 50 };
	hourglassDown[1] = { cx - hgSize, cy - hgDownSize };
	hourglassDown[2] = { cx + hgSize, cy - hgDownSize };
}

void MakePentagon() {
	ptgColor = RGB(255, 255, 0);

	int size = 100;

	for (int i = 0; i < 5; i++) {
		double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

		pentagon[i].x = cx + (int)(cos(angle) * size) + offset;
		pentagon[i].y = cy + (int)(sin(angle) * size);
	}
}

void MakePie() {
	pieColor = RGB(0, 255, 0);

	pie.left = cx - hgSize;
	pie.top = cy + offset - 150;
	pie.right = cx + hgSize;
	pie.bottom = cy + offset;

	pie = { pie.left, pie.top, pie.right, pie.bottom };
	int pieWidth = pie.right - pie.left;
	int pieHeigt = pie.bottom - pie.top;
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL, 0, 0, 1024, 850, NULL, (HMENU)NULL, hInstance, NULL);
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
	
	static int select;

	COLORREF penColor = RGB(0, 0, 255);

	static BOOL pressC = FALSE;
	static BOOL pressS = FALSE;
	static BOOL pressP = FALSE;
	static BOOL pressE = FALSE;

	static BOOL showCenter = FALSE;
	static BOOL firstShowCenter = TRUE;

	static int posCir = 0;
	static int posHg = 1;
	static int posPtg = 2;
	static int posPie = 3;

	int cirX, cirY;
	int hgX, hgY;
	int ptgX, ptgY;
	int pieX, pieY;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		select = rand() % 4;

		MakeCir();
		MakeHgUp();
		MakeHgDown();
		MakePentagon();
		MakePie();

		break;
	case WM_KEYDOWN:
		if (wParam == 'c' || wParam == 'C') {
			pressC = TRUE;
			firstShowCenter = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 's' || wParam == 'S') {
			pressS = TRUE;
			firstShowCenter = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'p' || wParam == 'P') {
			pressP = TRUE;
			firstShowCenter = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'e' || wParam == 'E') {
			pressE = TRUE;
			firstShowCenter = FALSE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_LEFT) {
			firstShowCenter = FALSE;
			posCir = (posCir + 1) % 4;
			posHg = (posHg + 1) % 4;
			posPtg = (posPtg + 1) % 4;
			posPie = (posPie + 1) % 4;

			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_RIGHT) {
			firstShowCenter = FALSE;
			posCir = (posCir + 3) % 4;
			posHg = (posHg + 3) % 4;
			posPtg = (posPtg + 3) % 4;
			posPie = (posPie + 3) % 4;

			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_UP) {
			firstShowCenter = FALSE;
			if (posCir == 1) {
				posCir = 3;
			}
			else if (posCir == 3) {
				posCir = 1;
			}

			if (posHg == 1) {
				posHg = 3;
			}
			else if (posHg == 3) {
				posHg = 1;
			}

			if (posPtg == 1) {
				posPtg = 3;
			}
			else if (posPtg == 3) {
				posPtg = 1;
			}

			if (posPie == 1) {
				posPie = 3;
			}
			else if (posPie == 3) {
				posPie = 1;
			}

			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == VK_DOWN) {
			firstShowCenter = FALSE;
			if (posCir == 0) {
				posCir = 2;
			}
			else if (posCir == 2) {
				posCir = 0;
			}
			if (posHg == 0) {
				posHg = 2;
			}
			else if (posHg == 2) {
				posHg = 0;
			}
			if (posPtg == 0) {
				posPtg = 2;
			}
			else if (posPtg == 2) {
				posPtg = 0;
			}
			if (posPie == 0) {
				posPie = 2;
			}
			else if (posPie == 2) {
				posPie = 0;
			}
			
			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		break;
	case WM_KEYUP:
		if (wParam == 'c' || wParam == 'C') {
			pressC = FALSE;
			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 's' || wParam == 'S') {
			pressS = FALSE;
			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'p' || wParam == 'P') {
			pressP = FALSE;
			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		else if (wParam == 'e' || wParam == 'E') {
			pressE = FALSE;
			showCenter = TRUE;
			InvalidateRect(hWnd, NULL, true);
		}
		break;
	case WM_CHAR:
		hDC = GetDC(hWnd);

		if (wParam == 'q') {
			PostQuitMessage(0);
		}
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		switch (posCir) {
		case 0: cirX = cx - offset; cirY = cy; break;
		case 1: cirX = cx; cirY = cy - offset + 50; break;
		case 2: cirX = cx + offset; cirY = cy; break;
		case 3: cirX = cx; cirY = cy + offset - 50; break;
		}
		switch (posHg) {
		case 0: hgX = cx - offset; hgY = cy - 50; break;
		case 1: hgX = cx; hgY = cy - offset; break;
		case 2: hgX = cx + offset; hgY = cy - 50; break;
		case 3: hgX = cx; hgY = cy + offset - 100; break;
		}
		switch (posPtg) {
		case 0: ptgX = cx - offset; ptgY = cy; break;
		case 1: ptgX = cx; ptgY = cy - offset + 50; break;
		case 2: ptgX = cx + offset; ptgY = cy; break;
		case 3: ptgX = cx; ptgY = cy + offset - 50; break;
		}
		switch (posPie) {
		case 0: pieX = cx - offset; pieY = cy + 70; break;
		case 1: pieX = cx; pieY = cy - offset + 150; break;
		case 2: pieX = cx + offset; pieY = cy + 70; break;
		case 3: pieX = cx; pieY = cy + offset; break;
		}

		hPen = CreatePen(PS_SOLID, 3, penColor);
		oldPen = (HPEN)SelectObject(hDC, hPen);

		Rectangle(hDC, center.left, center.top, center.right, center.bottom);

		if (firstShowCenter == TRUE) {
			if (select == 0) {
				hBrush = CreateSolidBrush(cirColor);
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				Ellipse(hDC, cx - cirSize - 50, cy - cirSize, cx + cirSize + 50, cy + cirSize);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
			else if (select == 1) {
				hBrush = CreateSolidBrush(hgColor);
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				POINT hourglassLeft[3] = { {cx, cy}, {cx - 100, cy + hgSize}, {cx - 100, cy - hgSize} };
				Polygon(hDC, hourglassLeft, 3);

				POINT hourglassRight[3] = { {cx, cy}, {cx + 100, cy + hgSize}, {cx + 100, cy - hgSize} };
				Polygon(hDC, hourglassRight, 3);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
			else if (select == 2) {
				hBrush = CreateSolidBrush(ptgColor);
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				int size = 100;

				for (int i = 0; i < 5; i++) {
					double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

					pentagon[i].x = cx + (int)(cos(angle) * size);
					pentagon[i].y = cy + (int)(sin(angle) * size);
				}

				Polygon(hDC, pentagon, 5);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
			else if (select == 3) {
				hBrush = CreateSolidBrush(pieColor);
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				Pie(hDC, pie.left, cy - 85, pie.right, cy + 85, cx + 100, cy, cx, cy - 150);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
		}
		else if (firstShowCenter == FALSE) {

		}

		if (pressC) {
			COLORREF cirColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(cirColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Ellipse(hDC, cirX - cirSize, cirY - cirSize, cirX + cirSize, cirY + cirSize);
			Ellipse(hDC, cx - cirSize - 50, cy - cirSize, cx + cirSize + 50, cy + cirSize);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			hBrush = CreateSolidBrush(cirColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Ellipse(hDC, cirX - cirSize, cirY - cirSize, cirX + cirSize, cirY + cirSize);

			if (showCenter && posCir == 1) {
				Ellipse(hDC, cx - cirSize, cy - cirSize, cx + cirSize, cy + cirSize);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		
		if (pressS) {
			firstShowCenter = FALSE;
			COLORREF hgColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(hgColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			for (int i = 0; i < 3; i++) {
				tempUp[i].x = hourglassUp[i].x + (hgX - cx);
				tempUp[i].y = hourglassUp[i].y + (hgY - cy + 305);
			}

			for (int i = 0; i < 3; i++) {
				tempDown[i].x = hourglassDown[i].x + (hgX - cx);
				tempDown[i].y = hourglassDown[i].y + (hgY - 80);
			}

			Polygon(hDC, tempUp, 3);
			Polygon(hDC, tempDown, 3);

			POINT hourglassLeft[3] = { {cx, cy}, {cx - 100, cy + hgSize}, {cx - 100, cy - hgSize} };
			Polygon(hDC, hourglassLeft, 3);

			POINT hourglassRight[3] = { {cx, cy}, {cx + 100, cy + hgSize}, {cx + 100, cy - hgSize} };
			Polygon(hDC, hourglassRight, 3);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			firstShowCenter = FALSE;
			hBrush = CreateSolidBrush(hgColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			for (int i = 0; i < 3; i++) {
				tempUp[i].x = hourglassUp[i].x + (hgX - cx);
				tempUp[i].y = hourglassUp[i].y + (hgY - cy + 305);
			}

			for (int i = 0; i < 3; i++) {
				tempDown[i].x = hourglassDown[i].x + (hgX - cx);
				tempDown[i].y = hourglassDown[i].y + (hgY - 80);
			}

			Polygon(hDC, tempUp, 3);
			Polygon(hDC, tempDown, 3);

			if (showCenter && posHg == 1) {
				POINT hourglassLeft[3] = { {cx, cy}, {cx - 100, cy + hgSize}, {cx - 100, cy - hgSize} };
				Polygon(hDC, hourglassLeft, 3);

				POINT hourglassRight[3] = { {cx, cy}, {cx + 100, cy + hgSize}, {cx + 100, cy - hgSize} };
				Polygon(hDC, hourglassRight, 3);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		if (pressP) {
			firstShowCenter = FALSE;
			COLORREF ptgColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(ptgColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int tempSize = 100;

			for (int i = 0; i < 5; i++) {
				double tempAngle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

				tempPtg[i].x = cx + (int)(cos(tempAngle) * tempSize) + ptgX - cx;
				tempPtg[i].y = cy + (int)(sin(tempAngle) * tempSize) + ptgY - cy;
			}

			Polygon(hDC, tempPtg, 5);

			POINT pentagonTurn[5];

			int sizeTurn = 100;

			for (int i = 0; i < 5; i++) {
				double angleTurn = (2 * 3.14159 / 5) * i - 3.14159 / 2 * 3;

				pentagonTurn[i].x = cx + (int)(cos(angleTurn) * sizeTurn);
				pentagonTurn[i].y = cy + (int)(sin(angleTurn) * sizeTurn);
			}

			Polygon(hDC, pentagonTurn, 5);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			firstShowCenter = FALSE;
			hBrush = CreateSolidBrush(ptgColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int tempSize = 100;

			for (int i = 0; i < 5; i++) {
				double tempAngle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

				tempPtg[i].x = cx + (int)(cos(tempAngle) * tempSize) + ptgX - cx;
				tempPtg[i].y = cy + (int)(sin(tempAngle) * tempSize) + ptgY - cy;
			}

			Polygon(hDC, tempPtg, 5);

			if (showCenter && posPtg == 1) {
				int size = 100;

				for (int i = 0; i < 5; i++) {
					double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2 * 3;

					pentagon[i].x = cx + (int)(cos(angle) * size);
					pentagon[i].y = cy + (int)(sin(angle) * size);
				}

				Polygon(hDC, pentagon, 5);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		if (pressE) {
			firstShowCenter = FALSE;
			COLORREF pieColorTurn = RGB(rand() % 256, rand() % 256, rand() % 256);

			hBrush = CreateSolidBrush(pieColorTurn);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Pie(hDC, pieX - hgSize, pieY - 150, pieX + hgSize, pieY, pieX, pieY - 150, pieX + hgSize, pieY - 75);

			Pie(hDC, pie.left, cy - 85, pie.right, cy + 85, cx + 100, cy, cx, cy - 150);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else {
			firstShowCenter = FALSE;
			hBrush = CreateSolidBrush(pieColor);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Pie(hDC, pieX - hgSize, pieY - 150, pieX + hgSize, pieY, pieX, pieY - 150, pieX + hgSize, pieY - 75);

			if (showCenter && posPie == 1) {
				Pie(hDC, pie.left, cy - 85, pie.right, cy + 85, cx + 100, cy, cx, cy - 150);

				showCenter = FALSE;
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		SelectObject(hDC, oldPen);
		DeleteObject(hPen);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}