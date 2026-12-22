#include <windows.h>
#include <tchar.h>
#include <time.h>

typedef struct {
	int x;
	int y;
	int n;
	int count;
	COLORREF textColor;
	COLORREF bgColor;
} DrawInfo;

DrawInfo history[10];	// 최대 10번까지 저장
int historyCount = 0;	// 현재까지 저장된 개수
int inputStep = 0;		// 어느 단계인지 - 0 = x, 1 = y, 2 = n, 3 = count
DrawInfo current;		// 현재 입력 중인 값 저장
int val = 0;			// 현재 입력 중인 숫자
int showHistory = 0;
int showCurrent = 0;

int WndW = 800;
int WndH = 600;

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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, WndW, WndH, NULL, (HMENU)NULL, hInstance, NULL);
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

	static TCHAR inputBuf[20];
	static int textCount;
	RECT rect;

	static int CursorX = 0;
	static int CursorY = 500;
	
	current.bgColor = RGB(rand() % 256, rand() % 256, rand() % 256);
	current.textColor = RGB(rand() % 256, rand() % 256, rand() % 256);

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		CreateCaret(hWnd, NULL, 1, 20);
		ShowCaret(hWnd);
		textCount = 0;
		break;

	case WM_CHAR:
		hDC = GetDC(hWnd);

		if (wParam >= '0' && wParam <= '9') {
			val = val * 10 + (wParam - '0');
			inputBuf[textCount++] = wParam;
		}
		else if (wParam == ' ') {
			if (val == 0 && (inputBuf[textCount - 1] == ' ' || textCount == 0)) {
				break;
			}
			switch (inputStep) {
			case 0: current.x = val;
				break;
			case 1: current.y = val;
				break;
			case 2: current.n = val;
				break;
			case 3: current.count = val;
				if (historyCount < 10) {
					history[historyCount++] = current;
				}
				showCurrent = 1;
				inputStep = -1;
				break;
			}
			inputStep++;
			val = 0;
			inputBuf[textCount++] = ' ';
		}
		else if (wParam == 'q') {
			PostQuitMessage(0);
		}
		else if (wParam == 'a') {
			showHistory = 1;
		}
		else if (wParam == 'r') {
			historyCount = 0;
		}
		else if (wParam == VK_BACK) {
			if (textCount > 0) {
				if (inputBuf[textCount - 1] != ' ') {
					textCount--;
					inputBuf[textCount] = '\0';
					val /= 10;
				}
			}
		}
		else if (wParam == VK_RETURN) {
			textCount = 0;
			inputBuf[0] = '\0';
			inputStep = 0;
			val = 0;
			showHistory = 0;
			showCurrent = 0;
		}
		inputBuf[textCount] = '\0';
		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		
		SIZE textSize;
		GetTextExtentPoint32(hDC, inputBuf, lstrlen(inputBuf), &textSize);

		TextOut(hDC, CursorX, CursorY, inputBuf, lstrlen(inputBuf));

		if (showHistory != 0) {
			for (int i = 0; i < historyCount; i++) {
				SetTextColor(hDC, history[i].textColor);
				SetBkColor(hDC, history[i].bgColor);

				TCHAR numStr[10];
				wsprintf(numStr, L"%d", history[i].n);

				SIZE DrawTextSize;
				GetTextExtentPoint32(hDC, numStr, lstrlen(numStr), &DrawTextSize);

				for (int row = 0; row < history[i].count; row++) {
					for (int col = 0; col < history[i].count; col++) {
						TextOut(hDC, history[i].x + col * DrawTextSize.cx, history[i].y + row * DrawTextSize.cy, numStr, lstrlen(numStr));
					}
				}
			}
		}
		else if(showCurrent != 0) {
			if (historyCount > 0) {
				SetTextColor(hDC, history[historyCount - 1].textColor);
				SetBkColor(hDC, history[historyCount - 1].bgColor);

				TCHAR numStr[10];
				wsprintf(numStr, L"%d", history[historyCount - 1].n);

				SIZE DrawTextSize;
				GetTextExtentPoint32(hDC, numStr, lstrlen(numStr), &DrawTextSize);

				for (int row = 0; row < history[historyCount - 1].count; row++) {
					for (int col = 0; col < history[historyCount - 1].count; col++) {
						TextOut(hDC, history[historyCount - 1].x + col * DrawTextSize.cx, history[historyCount - 1].y + row * DrawTextSize.cy, numStr, lstrlen(numStr));
					}
				}
			}
		}

		SetCaretPos(CursorX + textSize.cx, CursorY);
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