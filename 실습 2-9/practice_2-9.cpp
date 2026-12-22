#include <windows.h>
#include <tchar.h>
#include <ctype.h>

#define textLimit 30
#define rowLimit 9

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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_HSCROLL, 0, 0, WndW, WndH, NULL, (HMENU)NULL, hInstance, NULL);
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

	static TCHAR strSave[10][31];
	static TCHAR original[10][31];
	static int lineIndex = 0;
	static int x = 0;
	static int y = 0;
	static int count = 0;
	static int cursorX = 0;
	static int maxLine = 0;

	static int freqChar[256] = { 0 };
	static int max = 0;

	static BOOL insertMode = TRUE;
	static BOOL f1Mode = TRUE;
	static BOOL f2Mode = TRUE;
	static BOOL f5Mode = TRUE;

	switch (uMsg) {
	case WM_CREATE:
		CreateCaret(hWnd, NULL, 1, 20);
		ShowCaret(hWnd);
		break;
	case WM_KEYDOWN:
		hDC = GetDC(hWnd);

		if (wParam == VK_LEFT) {
			if (cursorX > 0) {
				cursorX--;
			}
		}
		else if (wParam == VK_RIGHT) {
			if (cursorX < count) {
				cursorX++;
			}
		}
		else if (wParam == VK_UP) {
			if (lineIndex > 0) {
				lineIndex--;

				int upLen = lstrlen(strSave[lineIndex]);
				if (cursorX > upLen)
					cursorX = upLen;
				count = upLen;
			}
		}
		else if (wParam == VK_DOWN) {
			if (lineIndex < maxLine) {
				lineIndex++;

				int downLen = lstrlen(strSave[lineIndex]);
				if (cursorX > downLen)
					cursorX = downLen;
				count = downLen;
			}
		}
		//else if (wParam == VK_TAB) {
		//	int tabSize = 4;

		//	for (int t = 0; t < tabSize; t++) {

		//		// 1. 현재 줄이 꽉 찼으면 다음 줄로 넘김
		//		if (count >= textLimit) {

		//			if (lineIndex < rowLimit) {

		//				// 마지막 문자 저장
		//				TCHAR overflow = strSave[lineIndex][textLimit - 1];

		//				// 다음 줄로 이동
		//				int nextLine = lineIndex + 1;

		//				// 다음 줄 뒤로 밀기
		//				int nextLen = lstrlen(strSave[nextLine]);
		//				for (int i = nextLen - 1; i >= 0; i--) {
		//					strSave[nextLine][i + 1] = strSave[nextLine][i];
		//				}

		//				// 첫 번째 위치에 overflow 삽입
		//				strSave[nextLine][0] = overflow;

		//				strSave[nextLine][nextLen + 1] = '\0';

		//				// 현재 줄 길이 유지
		//				strSave[lineIndex][textLimit - 1] = '\0';
		//				count = textLimit - 1;
		//			}
		//		}

		//		// 2. 삽입 (뒤에서 밀기)
		//		for (int i = count - 1; i >= cursorX; i--) {
		//			strSave[lineIndex][i + 1] = strSave[lineIndex][i];
		//		}

		//		// 3. 공백 삽입
		//		strSave[lineIndex][cursorX] = ' ';

		//		cursorX++;
		//		count++;

		//		strSave[lineIndex][count] = '\0';
		//	}
		//}
		else if (wParam == VK_HOME) {
			cursorX = 0;
		}
		else if (wParam == VK_END) {
			cursorX = count;
		}
		else if (wParam == VK_INSERT) {
			insertMode = !insertMode;
		}
		else if (wParam == VK_DELETE) {
			if (cursorX < count) {
				for (int i = cursorX; i < count; i++) {
					strSave[lineIndex][i] = strSave[lineIndex][i + 1];
				}
				count--;
				strSave[lineIndex][count] = '\0';
			}
			else if (cursorX == count && count >= textLimit) {
				if (lineIndex < maxLine) {
					int nextLen = lstrlen(strSave[lineIndex + 1]);

					if (nextLen > 0) {
						for (int j = 0; j < nextLen; j++) {
							strSave[lineIndex + 1][j] = strSave[lineIndex + 1][j + 1];
						}

						strSave[lineIndex + 1][nextLen - 1] = '\0';
					}
					else {
						for (int k = lineIndex + 1; k < maxLine; k++) {
							lstrcpy(strSave[k], strSave[k + 1]);
						}

						strSave[maxLine][0] = '\0';
						maxLine--;
					}

					strSave[lineIndex][count] = '\0';
				}
			}
			else if (cursorX == count && lineIndex < maxLine) {
				int currentLen = lstrlen(strSave[lineIndex]);
				int nextLen = lstrlen(strSave[lineIndex + 1]);

				int space = textLimit - currentLen;

				if (nextLen <= space) {
					for (int i = 0; i < nextLen; i++) {
						strSave[lineIndex][count++] = strSave[lineIndex + 1][i];
					}

					for (int j = lineIndex + 1; j < maxLine; j++) {
						lstrcpy(strSave[j], strSave[j + 1]);
					}

					strSave[maxLine][0] = '\0';
					maxLine--;
				}
				else {
					for (int i = 0; i < space; i++) {
						strSave[lineIndex][count++] = strSave[lineIndex + 1][i];
					}

					for (int j = 0; j < nextLen - space; j++) {
						strSave[lineIndex + 1][j] = strSave[lineIndex + 1][j + space];
					}

					strSave[lineIndex + 1][nextLen - space] = '\0';
				}

				strSave[lineIndex][count] = '\0';
			}
		}
		else if (wParam == VK_PRIOR) {  // Page Up

			if (maxLine >= 0) {

				int total = maxLine + 1;

				lineIndex = (lineIndex - 3) % total;
				if (lineIndex < 0)
					lineIndex += total;

				int len = lstrlen(strSave[lineIndex]);
				if (cursorX > len)
					cursorX = len;

				count = len;
			}
		}
		else if (wParam == VK_NEXT) {	// page down
			if (maxLine >= 0) {

				int total = maxLine + 1;

				lineIndex = (lineIndex + 3) % total;

				int len = lstrlen(strSave[lineIndex]);
				if (cursorX > len)
					cursorX = len;

				count = len;
			}
		}
		else if (wParam == VK_F1) {
			f1Mode = !f1Mode;

			if (f1Mode) {
				for (int i = 0; i <= maxLine; i++) {
					for (int j = 0; j < lstrlen(strSave[i]); j++) {
						strSave[i][j] = _totlower(strSave[i][j]);
					}
				}
			}
			else {
				for (int i = 0; i <= maxLine; i++) {
					for (int j = 0; j < lstrlen(strSave[i]); j++) {
						strSave[i][j] = _totupper(strSave[i][j]);
					}
				}
			}
		}
		else if (wParam == VK_F2) {
			f2Mode = !f2Mode;

			for (int i = 0; i <= maxLine; i++) {
				for (int j = 0; j < lstrlen(strSave[i]); j++) {
					original[i][j] = strSave[i][j];
				}
			}

			if (!f2Mode) {
				for (int i = 0; i <= maxLine; i++) {
					for (int j = 0; j < lstrlen(strSave[i]); j++) {
						if (isdigit(strSave[i][j])) {
							for (int k = count - 1; k >= j; k--) {
								strSave[i][k + 4] = strSave[i][k];
							}
							for (int r = j; r < j + 4; r++) {
								strSave[i][r] = '*';
							}
							break;
						}
					}
				}
			}
			else {
				for (int i = 0; i <= maxLine; i++) {
					for (int j = 0; j < lstrlen(strSave[i]); j++) {
						if (strSave[i][j] == '*') {
							for (int k = j; k < j + 4; k++) {
								strSave[i][k] = strSave[i][k + 4];
							}
							break;
						}
					}
				}
			}
		}
		else if (wParam == VK_F5) {
			static TCHAR originalF5[rowLimit + 1][textLimit + 1];

			f5Mode = !f5Mode;

			if (!f5Mode) {
				for (int i = 0; i <= maxLine; i++) {
					lstrcpy(originalF5[i], strSave[i]);
					for (int j = 0; j < lstrlen(strSave[i]); j++) {
						if (originalF5[i][j] != ' ') {
							freqChar[(unsigned char)originalF5[j]]++;
						}
					}
					for (int k = 0; k < 256; k++) {
						if (freqChar[k] > max) {
							max = freqChar[k];
						}
					}
					for (int r = 0; r < lstrlen(strSave[i]); r++) {
						if (originalF5[i][r] != ' ' && freqChar[(unsigned char)originalF5[r]] == max) {
							strSave[i][r] = '@';
						}
					}
					freqChar[256] = { 0 };
				}
			}
			else {
				for (int i = 0; i <= maxLine; i++) {
					for (int j = 0; j < lstrlen(strSave[i]); j++) {
							lstrcpy(strSave[i], originalF5[i]);
					}
				}
			} 
		}
		else if (wParam == VK_F7) {
			for (int i = 0; i <= maxLine; i++) {
				for (int j = 0; j < lstrlen(strSave[i]); j++) {
					if (isdigit(strSave[i][j])) {
						if (strSave[i][j] == '9') {
							strSave[i][j] = '0';
						}
						else {
							strSave[i][j] += 1;
						}
					}
				}
			}
		}
		else if (wParam == VK_F8) {
			for (int i = 0; i <= maxLine; i++) {
				for (int j = 0; j < lstrlen(strSave[i]); j++) {
					if (isdigit(strSave[i][j])) {
						if (strSave[i][j] == '0') {
							strSave[i][j] = '9';
						}
						else {
							strSave[i][j] -= 1;
						}
					}
				}
			}
		}

		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_CHAR:
		hDC = GetDC(hWnd);
		/*if (wParam == '\t') {
			return 0;
		}*/
		if (wParam == VK_ESCAPE) {
			memset(strSave, 0, sizeof(strSave));

			maxLine = 0;
			lineIndex = 0;
			count = 0;
			cursorX = 0;
		}
		else if (wParam == VK_BACK) {
			if (cursorX > 0) {
				for (int i = cursorX - 1; i < count; i++) {
					strSave[lineIndex][i] = strSave[lineIndex][i + 1];
				}
				cursorX--;
				count--;
				strSave[lineIndex][count] = '\0';
			}
			else if (lineIndex > 0 && count == 0) {
				maxLine--;
				lineIndex--;
				count = lstrlen(strSave[lineIndex]);
				cursorX = count;
				strSave[lineIndex][count] = '\0';
			}
		}
		else if (wParam == VK_RETURN) {
			if (lineIndex < rowLimit) {
				strSave[lineIndex][count] = '\0';

				lineIndex++;

				if (lineIndex > maxLine) {
					maxLine = lineIndex;
				}

				count = 0;
				cursorX = 0;
			}
		}
		else {
			if (cursorX >= textLimit) {
				if (lineIndex < rowLimit) {
					strSave[lineIndex][count] = '\0';
					lineIndex++;

					maxLine = 0;
					if (lineIndex > maxLine) {
						maxLine = lineIndex;
					}

					count = 0;
					strSave[lineIndex][count++] = wParam;
					cursorX = 1;
				}
				else {
					strSave[lineIndex][count] = '\0';
					lineIndex = 0;
					count = 0;
					cursorX = 0;
				}
			}
			else {
				if (f1Mode) {
					wParam = _totlower(wParam);
				}
				else {
					wParam = _totupper(wParam);
				}

				if (insertMode) {
					if (count < textLimit) {
						for (int i = count - 1; i >= cursorX; i--) {
							strSave[lineIndex][i + 1] = strSave[lineIndex][i];
						}

						strSave[lineIndex][cursorX] = wParam;
						cursorX++;
						count++;
					}
					else {
						TCHAR carry = strSave[lineIndex][textLimit - 1];

						for (int i = textLimit - 2; i >= cursorX; i--) {
							strSave[lineIndex][i + 1] = strSave[lineIndex][i];
						}

						strSave[lineIndex][cursorX] = wParam;

						int insertCurrentLine = lineIndex;

						while (1) {
							int insertNextLine = insertCurrentLine + 1;

							if (insertNextLine > rowLimit) break;

							int insertNextLen = lstrlen(strSave[insertNextLine]);

							if (insertNextLine > maxLine) {
								strSave[insertNextLine][0] = carry;
								strSave[insertNextLine][1] = '\0';
								maxLine = insertNextLine;
								break;
							}

							if (insertNextLen < textLimit) {
								for (int i = insertNextLen - 1; i >= 0; i--) {
									strSave[insertNextLine][i + 1] = strSave[insertNextLine][i];
								}

								strSave[insertNextLine][0] = carry;
								strSave[insertNextLine][insertNextLen + 1] = '\0';
								break;
							}

							TCHAR newCarry = strSave[insertNextLine][textLimit - 1];

							for (int j = textLimit - 2; j >= 0; j--) {
								strSave[insertNextLine][j + 1] = strSave[insertNextLine][j];
							}

							strSave[insertNextLine][0] = carry;

							carry = newCarry;
							insertCurrentLine = insertNextLine;

							if (insertCurrentLine >= rowLimit) {
								break;
							}
						}
					}
				}
				else {
					if (cursorX < textLimit) {
						strSave[lineIndex][cursorX] = wParam;
						cursorX++;
						if (cursorX > count)
							count = cursorX;
					}
				}
			}
		}

		//strSave[lineIndex][count] = '\0';

		InvalidateRect(hWnd, NULL, true);
		ReleaseDC(hWnd, hDC);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		SIZE textSize;
		GetTextExtentPoint32(hDC, strSave[lineIndex], lstrlen(strSave[lineIndex]), &textSize);

		SIZE cursorSize;
		GetTextExtentPoint32(hDC, strSave[lineIndex], cursorX, &cursorSize);

		for (int i = 0; i < 10; i++) {
			TextOut(hDC, x, y + i * 20, strSave[i], lstrlen(strSave[i]));
		}
		TextOut(hDC, x, y + lineIndex * 20, strSave[lineIndex], lstrlen(strSave[lineIndex]));

		SetCaretPos(x + cursorSize.cx, y + lineIndex * 20);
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