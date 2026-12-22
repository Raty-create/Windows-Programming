#include <windows.h>
#include <tchar.h>
#include <time.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"windows program 1";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int WndW = 800;
int WndH = 600;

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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, WndW, WndH, NULL, (HMENU)NULL, hInstance, NULL);
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}
	return Message.wParam;
}


/*LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	PAINTSTRUCT ps;
	HDC hDC;

	static int lineIndex = 1;
	static SIZE textSize;
	static TCHAR str[100];
	static TCHAR strSave[5][21];
	static int count = 0;

	static int x;
	static int y;
	static COLORREF textColor;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		x = rand() % 600;
		y = rand() % 500;

		textColor = RGB(rand() % 256, rand() % 256, rand() % 256);

		CreateCaret(hWnd, NULL, 2, 20);
		ShowCaret(hWnd);
		count = 0;
		break;
	
	case WM_CHAR:
		hDC = GetDC(hWnd);
		if (wParam == VK_BACK) {
			if (count > 0) {
				count--;
			}
			else if (lineIndex > 1 && count == 0) {
				lineIndex--;
				count = lstrlen(strSave[lineIndex]);
				for (int i = 0; i < count; i++) {
					str[i] = strSave[lineIndex][i];
				}
				strSave[lineIndex][count] = '\0';
			}
		}
		else if (wParam == VK_RETURN) {
			if (lineIndex < 5) {
				for (int i = 0; i < count; i++) {
					strSave[lineIndex][i] = str[i];
				}
				strSave[lineIndex][count] = '\0';

				for (int i = 0; i < count; i++) {
					str[i] = 0;
				}
				lineIndex++;
				count = 0;
			}
		}
		else if (wParam == VK_ESCAPE) {
			HideCaret(hWnd);
			DestroyCaret();
			PostQuitMessage(0);

			return DefWindowProc(hWnd, uMsg, wParam, lParam);
		}
		else {
			if (count >= 20) {
				if (lineIndex < 5) {
					for (int i = 0; i < count; i++) {
					strSave[lineIndex][i] = str[i];
					}
					strSave[lineIndex][count] = '\0';
					lineIndex++;
					count = 0;
					str[count++] = wParam;
				}
			}
			else {
				str[count++] = wParam;
			}
		}
		
		str[count] = '\0';
		
		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		GetTextExtentPoint32(hDC, str, lstrlen(str), &textSize);
		SetTextColor(hDC, textColor);
		for (int j = 0; j < lineIndex; j++) {
			TextOut(hDC, x, y + j * 20, strSave[j], lstrlen(strSave[j]));
			
		}
		TextOut(hDC, x, y + lineIndex * 20, str, lstrlen(str));
		
		SetCaretPos(x + textSize.cx, y + lineIndex * 20);
		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		HideCaret(hWnd);
		DestroyCaret();
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}*/

LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	PAINTSTRUCT ps;
	HDC hDC;

	static int lineIndex = 1;
	static SIZE textSize;
	static TCHAR str[100];
	static TCHAR strSave[5][21];
	static int count = 0;

	static int x;
	static int y;
	static int baseX, baseY;

	static int rightMargin, bottomMargin;
	static BOOL first = TRUE;

	static COLORREF textColor;
	int maxLen = 0;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		maxLen = rand() % 20;
		x = rand() % WndW;
		y = rand() % WndH;

		baseX = x;
		baseY = y;

		textColor = RGB(rand() % 256, rand() % 256, rand() % 256);

		CreateCaret(hWnd, NULL, 2, 20);
		ShowCaret(hWnd);
		count = 0;
		break;

	case WM_CHAR:
		hDC = GetDC(hWnd);
		if (wParam == VK_BACK) {
			if (count > 0) {
				count--;
			}
			else if (lineIndex > 1 && count == 0) {
				lineIndex--;
				count = lstrlen(strSave[lineIndex]);
				for (int i = 0; i < count; i++) {
					str[i] = strSave[lineIndex][i];
				}
				strSave[lineIndex][count] = '\0';
			}
		}
		else if (wParam == VK_RETURN) {
			baseY += 15;
			y = baseY;

			/*for (int i = 4; i > 0; i--) {
				lstrcpy(strSave[i], strSave[i - 1]);
			}
			strSave[0][0] = '\0';

			lineIndex++;*/
		}
		else if (wParam == VK_ESCAPE) {
			PostQuitMessage(0);
		}
		else {
			if (count >= 20) {
				if (lineIndex < 5) {
					for (int i = 0; i < count; i++) {
						strSave[lineIndex][i] = str[i];
					}
					strSave[lineIndex][count] = '\0';
					lineIndex++;
					count = 0;
					str[count++] = wParam;
				}
			}
			else {
				str[count++] = wParam;
			}
		}

		str[count] = '\0';

		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		for (int i = 1; i < lineIndex; i++) {
			GetTextExtentPoint32(hDC, strSave[i], lstrlen(strSave[i]), &textSize);
			if (textSize.cx > maxLen) {
				maxLen = textSize.cx;
			}
		}

		GetTextExtentPoint32(hDC, str, lstrlen(str), &textSize);
		if (textSize.cx > maxLen) {
			maxLen = textSize.cx;
		}

		RECT rect;
		GetClientRect(hWnd, &rect);

		if (first) {
			rightMargin = rect.right - (x + maxLen);
			bottomMargin = rect.bottom - (y + (lineIndex + 1) * 20);
			first = FALSE;
		}

		
		x = min(baseX, rect.right - maxLen);
		y = min(baseY, rect.bottom - (lineIndex + 1) * 20);

		x = max(x, 0);
		y = max(y, 0);
		
		
		SetTextColor(hDC, textColor);
		for (int j = 0; j < lineIndex; j++) {
			TextOut(hDC, x, y + j * 20, strSave[j], lstrlen(strSave[j]));
		}
		TextOut(hDC, x, y + lineIndex * 20, str, lstrlen(str));

		SetCaretPos(x + textSize.cx, y + lineIndex * 20);
		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		HideCaret(hWnd);
		DestroyCaret();
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}