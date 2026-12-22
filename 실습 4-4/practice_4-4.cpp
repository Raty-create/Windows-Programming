#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>
#include "resource.h"

#define ROW 10
#define COL 10
#define CELL 10

#define MINE_MARGIN cellSize / 4
#define ITEM_MARGIN cellSize / 6
#define PIE_MARGIN cellSize / 8
#define EMPTY_MARGIN cellSize / 14

#define MINE 0
#define ITEM 1
#define PIE 2
#define EMPTY 3

#define PIE_TL 0
#define PIE_TR 1
#define PIE_BL 2
#define PIE_BR 3

#define TIMER_HINT 1
#define HINT_TIME 500

#define SUM_MAX_COUNT_LIMIT 100
#define MINE_COUNT_LIMIT 20
#define ITEM_COUNT_LIMIT 10
#define PIE_COUNT_LIMIT 20
#define EMPTY_COUNT_LIMIT 30

int WndWidth, WndHeight, cellSize;

enum { CLOSE, OPEN };
enum { STOP_DRAGGING, DRAGGING };
enum { FAILURE, COMPLETE };

// 보드 셀 구조체
typedef struct {
	int type;
	int isOpen;
	int pieSet;
	int pieSlice;
	COLORREF color;
	BOOL isFlagged;
} Cell;

Cell board[ROW][COL];

COLORREF pieColors[5];

int isDragging;
POINT dragStart, dragEnd;

int hintOpened[ROW][COL];
int score;
int showScore = 0;

// 픽셀 -> 셀 인덱스 변환
void PixelToCell(int x, int y, int* r, int* c) {
	*r = y / cellSize;
	*c = x / cellSize;
}

// 초기 설정
void SuffleArray(int* arr, int n) {
	for (int i = n-1; i > 0; i--) {
		int j = rand() % (i + 1);
		
		int temp = arr[i];
		arr[i] = arr[j];
		arr[j] = temp;
	}
}

void InitBoard() {
	for (int i = 0; i < 5; i++)
		pieColors[i] = RGB(rand() % 200 + 50, rand() % 200 + 50, rand() % 200 + 50);

	int types[SUM_MAX_COUNT_LIMIT];
	int idx = 0;
	for (int i = 0; i < MINE_COUNT_LIMIT; i++) types[idx++] = MINE;
	for (int i = 0; i < ITEM_COUNT_LIMIT; i++) types[idx++] = ITEM;
	for (int i = 0; i < PIE_COUNT_LIMIT; i++) types[idx++] = PIE;
	for (int i = 0; i < EMPTY_COUNT_LIMIT; i++) types[idx++] = EMPTY;

	SuffleArray(types, SUM_MAX_COUNT_LIMIT);

	int pieIdx = 0;
	int sliceOrder[4] = { PIE_TL, PIE_TR, PIE_BL, PIE_BR };
	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			board[r][c].type = types[r * 10 + c];
			board[r][c].isOpen = CLOSE;
			board[r][c].isFlagged = FALSE;
			if (board[r][c].type == PIE) {
				board[r][c].pieSet = pieIdx / 4;
				board[r][c].pieSlice = sliceOrder[pieIdx % 4];
				board[r][c].color = pieColors[pieIdx / 4];
				pieIdx++;
			}
		}
	}
}

// 그리기
void DrawMine(HDC mDC, int r, int c) {
	int x = c * cellSize;
	int y = r * cellSize;
	int cx = x + cellSize / 2;
	int cy = y + cellSize / 2;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(mDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
	HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

	// 가로/세로
	MoveToEx(mDC, x + MINE_MARGIN - 5, cy, NULL);
	LineTo(mDC, x + cellSize - MINE_MARGIN + 5, cy);
	MoveToEx(mDC, cx, y + MINE_MARGIN - 5, NULL);
	LineTo(mDC, cx, y + cellSize - MINE_MARGIN + 5);

	// 대각선
	MoveToEx(mDC, x + MINE_MARGIN, y + MINE_MARGIN, NULL);
	LineTo(mDC, x + cellSize - MINE_MARGIN, y + cellSize - MINE_MARGIN);
	MoveToEx(mDC, x + cellSize - MINE_MARGIN, y + MINE_MARGIN, NULL);
	LineTo(mDC, x + MINE_MARGIN, y + cellSize - MINE_MARGIN);

	SelectObject(mDC, oldPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hPen);
	DeleteObject(hBrush);

	hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
	oldPen = (HPEN)SelectObject(mDC, hPen);
	hBrush = CreateSolidBrush(RGB(0, 0, 0));
	oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

	Ellipse(mDC, x + MINE_MARGIN, y + MINE_MARGIN, x + cellSize - MINE_MARGIN, y + cellSize - MINE_MARGIN);

	SelectObject(mDC, oldPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hPen);
	DeleteObject(hBrush);

	hPen = CreatePen(PS_SOLID, 1, RGB(240, 240, 240));
	oldPen = (HPEN)SelectObject(mDC, hPen);
	hBrush = CreateSolidBrush(RGB(240, 240, 240));
	oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

	Rectangle(mDC, cx - 8, cy - 8, cx, cy);

	SelectObject(mDC, oldPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hPen);
	DeleteObject(hBrush);
}

void DrawItem(HDC mDC, int r, int c) {
	int x = c * cellSize;
	int y = r * cellSize;
	int cx = x + cellSize / 2;
	int cy = y + cellSize / 2;

	POINT pts[4] = { { cx, y + ITEM_MARGIN }, { x + cellSize - ITEM_MARGIN, cy }, { cx, y + cellSize - ITEM_MARGIN }, { x + ITEM_MARGIN, cy } };

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(200, 150, 0));
	HPEN oldPen = (HPEN)SelectObject(mDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(RGB(255, 200, 0));
	HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

	Polygon(mDC, pts, 4);

	SelectObject(mDC, oldPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hPen);
	DeleteObject(hBrush);
}

COLORREF DarkenColor(COLORREF color, int amount) {
	int r = max(0, GetRValue(color) - amount);
	int g = max(0, GetGValue(color) - amount);
	int b = max(0, GetBValue(color) - amount);
	return RGB(r, g, b);
}

void DrawPieSlice(HDC mDC, int r, int c, int slice, COLORREF color) {
	int x = c * cellSize, y = r * cellSize;
	int cx = x + cellSize / 2, cy = y + cellSize / 2;
	int rx = cellSize / 2, ry = cellSize / 2;

	HPEN hPen = CreatePen(PS_SOLID, 2, DarkenColor(color, 60));
	HPEN oldPen = (HPEN)SelectObject(mDC, hPen);
	HBRUSH hBrush = CreateSolidBrush(color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

	switch (slice) {
	case PIE_TL:
		Pie(mDC, x + PIE_MARGIN, y + PIE_MARGIN, x + cellSize - PIE_MARGIN, y + cellSize - PIE_MARGIN, cx, y + PIE_MARGIN, x + PIE_MARGIN, cy);
		break;
	case PIE_TR:
		Pie(mDC, x + PIE_MARGIN, y + PIE_MARGIN, x + cellSize - PIE_MARGIN, y + cellSize - PIE_MARGIN, x + cellSize - PIE_MARGIN, cy, cx, y + PIE_MARGIN);
		break;
	case PIE_BL:
		Pie(mDC, x + PIE_MARGIN, y + PIE_MARGIN, x + cellSize - PIE_MARGIN, y + cellSize - PIE_MARGIN, x + PIE_MARGIN, cy, cx, y + cellSize - PIE_MARGIN);
		break;
	case PIE_BR:
		Pie(mDC, x + PIE_MARGIN, y + PIE_MARGIN, x + cellSize - PIE_MARGIN, y + cellSize - PIE_MARGIN, cx, y + cellSize - PIE_MARGIN, x + cellSize - PIE_MARGIN, cy);
		break;
	}

	SelectObject(mDC, oldPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hPen);
	DeleteObject(hBrush);
}

void DrawEmpty(HDC mDC, int r, int c) {
	int x = c * cellSize;
	int y = r * cellSize;
	int cx = x + cellSize / 2;
	int cy = y + cellSize / 2;

	RECT rect = { x + EMPTY_MARGIN, y + EMPTY_MARGIN, (x + cellSize) - EMPTY_MARGIN, (y + cellSize) - EMPTY_MARGIN };

	HBRUSH hBrush = CreateSolidBrush(RGB(200, 200, 200));
	FillRect(mDC, &rect, hBrush);
	DeleteObject(hBrush);
}

void DrawFlag(HDC mDC, int r, int c) {
	int x = c * cellSize;
	int y = r * cellSize;
	int cx = x + cellSize / 2;
	int cy = y + cellSize / 2;

	HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(mDC, hPen);

	MoveToEx(mDC, cx, y + cellSize / 4, NULL);
	LineTo(mDC, cx, y + cellSize - cellSize / 5);

	SelectObject(mDC, oldPen);
	DeleteObject(hPen);

	HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
	HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, hBrush);
	
	Rectangle(mDC, cx - cellSize / 6, cy + cellSize / 6, cx + cellSize / 6, cy + cellSize / 5);
	Rectangle(mDC, cx - cellSize / 4, cy + cellSize / 5, cx + cellSize / 4, cy + cellSize / 3);

	SelectObject(mDC, oldBrush);
	DeleteObject(hBrush);

	hPen = CreatePen(PS_SOLID, 1, RGB(255, 50, 0));
	oldPen = (HPEN)SelectObject(mDC, hPen);
	hBrush = CreateSolidBrush(RGB(255, 50, 0));
	oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

	POINT tri[3] = { {cx, y + cellSize / 5}, {cx - cellSize / 4, y + cellSize / 3}, {cx, y + cellSize / 2} };
	Polygon(mDC, tri, 3);

	SelectObject(mDC, oldPen);
	DeleteObject(hPen);
	SelectObject(mDC, oldBrush);
	DeleteObject(hBrush);
}

void DrawCell(HDC mDC, int r, int c) {
	if (board[r][c].isFlagged && board[r][c].isOpen == CLOSE) {
		DrawFlag(mDC, r, c);
		return;
	}

	if (board[r][c].isOpen == CLOSE) return;

	switch (board[r][c].type) {
	case MINE:
		DrawMine(mDC, r, c);
		break;
	case ITEM:
		DrawItem(mDC, r, c);
		break;
	case PIE:
		DrawPieSlice(mDC, r, c, board[r][c].pieSlice, board[r][c].color);
		break;
	case EMPTY:
		DrawEmpty(mDC, r, c);
		break;
	}
}

void DrawCompletedPies(HDC mDC) {
	int boardRight = cellSize * COL;
	int pieSize = 60;
	int margin = 10;

	for (int i = 0; i < 5; i++) {
		int x = boardRight + 20;
		int y = 20 + i * (pieSize + margin);
		int cx = x + pieSize / 2;
		int cy = y + pieSize / 2;

		for (int r = 0; r < ROW; r++) {
			for (int c = 0; c < COL; c++) {
				if (board[r][c].type == PIE && board[r][c].pieSet == i && board[r][c].isOpen == OPEN) {
					COLORREF color = board[r][c].color;
					HPEN hPen = CreatePen(PS_SOLID, 1, color);
					HPEN oldPen = (HPEN)SelectObject(mDC, hPen);
					HBRUSH hBrush = CreateSolidBrush(color);
					HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, hBrush);

					switch (board[r][c].pieSlice) {
					case PIE_TL:
						Pie(mDC, x, y, x + pieSize, y + pieSize, cx, y, x, cy);
						break;
					case PIE_TR:
						Pie(mDC, x, y, x + pieSize, y + pieSize, x + pieSize, cy, cx, y);
						break;
					case PIE_BL:
						Pie(mDC, x, y, x + pieSize, y + pieSize, x, cy, cx, y + pieSize);
						break;
					case PIE_BR:
						Pie(mDC, x, y, x + pieSize, y + pieSize, cx, y + pieSize, x + pieSize, cy);
						break;
					}

					SelectObject(mDC, oldPen);
					SelectObject(mDC, oldBrush);
					DeleteObject(hPen);
					DeleteObject(hBrush);
				}
			}
		}

		HPEN outPen = CreatePen(PS_SOLID, 2, RGB(180, 180, 180));
		HPEN oldPen = (HPEN)SelectObject(mDC, outPen);
		SelectObject(mDC, GetStockObject(NULL_BRUSH));

		Ellipse(mDC, x, y, x + pieSize, y + pieSize);

		SelectObject(mDC, oldPen);
		DeleteObject(outPen);
	}
}

void DrawBoard(HDC mDC, int cellSize) {
	HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(mDC, gridPen);

	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			HBRUSH bg = CreateSolidBrush(board[r][c].isOpen == CLOSE ? RGB(180, 180, 200) : RGB(240, 240, 240));
			RECT cell = { c * cellSize, r * cellSize, (c + 1) * cellSize, (r + 1) * cellSize };
			FillRect(mDC, &cell, bg);
			DeleteObject(bg);

			HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(100, 100, 120));
			HPEN oldPen = (HPEN)SelectObject(mDC, gridPen);
			SelectObject(mDC, GetStockObject(NULL_BRUSH));
			Rectangle(mDC, c * cellSize, r * cellSize, (c + 1) * cellSize, (r + 1) * cellSize);
			SelectObject(mDC, oldPen);
			DeleteObject(gridPen);

			DrawCell(mDC, r, c);
		}
	}

	SelectObject(mDC, oldPen);
	DeleteObject(gridPen);
}

void DrawScore(HDC mDC) {
	WCHAR buf[64];

	HFONT hFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"맑은 고딕");
	HFONT oldFont = (HFONT)SelectObject(mDC, hFont);

	SetTextColor(mDC, RGB(50, 50, 150));
	SetBkMode(mDC, TRANSPARENT);

	wsprintf(buf, L"Score: %d / 5", score);
	TextOut(mDC, WndWidth - 130, 10, buf, lstrlen(buf));

	SelectObject(mDC, oldFont);
	DeleteObject(hFont);
}

// 게임 로직
int CheckPieComplete(int pieSet) {
	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			if (board[r][c].type == PIE && board[r][c].pieSet == pieSet && board[r][c].isOpen == CLOSE)
				return FAILURE;
		}
	}

	return COMPLETE;
}

void OpenPieSet(int pieSet) {
	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			if (board[r][c].type == PIE && board[r][c].pieSet == pieSet)
				board[r][c].isOpen = OPEN;
		}
	}
}

void OpenAllCell() {
	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			board[r][c].isOpen = OPEN;
		}
	}
}

void CheckAllSets(HWND hWnd) {
	score = 0;
	for (int i = 0; i < 5; i++) {
		if (CheckPieComplete(i))
			score++;
		if (score == 5) {
			OpenAllCell();
			InvalidateRect(hWnd, NULL, FALSE);
			MessageBox(hWnd, L"클리어!", L"END", MB_OK);
			DestroyWindow(hWnd);
		}
	}
}

void OpenCell(HWND hWnd, int r, int c) {
	if (r < 0 || r >= ROW || c < 0 || c >= COL) return;
	if (board[r][c].isOpen == OPEN) return;

	board[r][c].isOpen = OPEN;

	switch (board[r][c].type) {
	case MINE:
		OpenAllCell();
		InvalidateRect(hWnd, NULL, FALSE);
		MessageBox(hWnd, L"펑!", L"GAME OVER", MB_OK);
		DestroyWindow(hWnd);
		break;
	case ITEM:
		for (int r = 0; r < ROW; r++) {
			for (int c = 0; c < COL; c++) {
				if (board[r][c].type == PIE && board[r][c].isOpen == OPEN)
					OpenPieSet(board[r][c].pieSet);
			}
		}
		CheckAllSets(hWnd);
		break;
	case PIE:
		CheckAllSets(hWnd);
		break;
	}
}

void OpenArea(HWND hWnd, POINT p1, POINT p2) {
	int r1, r2, c1, c2;
	PixelToCell(min(p1.x, p2.x), min(p1.y, p2.y), &r1, &c1);
	PixelToCell(max(p1.x, p2.x), max(p1.y, p2.y), &r2, &c2);

	for (int r = r1; r <= r2; r++) {
		for (int c = c1; c <= c2; c++)
			OpenCell(hWnd, r, c);
	}
}

// 힌트
void ShowHint(HWND hWnd) {
	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++)
			hintOpened[r][c] = CLOSE;
	}

	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			if (board[r][c].isOpen == CLOSE) {
				board[r][c].isOpen = OPEN;
				hintOpened[r][c] = OPEN;
			}
		}
	}

	SetTimer(hWnd, TIMER_HINT, HINT_TIME, NULL);
}

void HideHint() {
	for (int r = 0; r < ROW; r++) {
		for (int c = 0; c < COL; c++) {
			if (hintOpened[r][c] == OPEN) {
				board[r][c].isOpen = CLOSE;
				hintOpened[r][c] = CLOSE;
			}
		}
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 1024, 768, NULL, LoadMenu(g_hInst, MAKEINTRESOURCE(IDR_MENU1)), hInstance, NULL);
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
	HBITMAP hBitmap, oldBitMap;

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	cellSize = min(WndWidth, WndHeight) / CELL;

	static int mx, my, r, c;
	static int firstResult, secondResult;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		InitBoard();
		break;
	case WM_LBUTTONDOWN:
		isDragging = DRAGGING;
		dragStart.x = LOWORD(lParam);
		dragStart.y = HIWORD(lParam);
		dragEnd = dragStart;

		break;
	case WM_MOUSEMOVE:
		if (isDragging == DRAGGING) {
			dragEnd.x = LOWORD(lParam);
			dragEnd.y = HIWORD(lParam);
			OpenArea(hWnd, dragStart, dragEnd);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONUP:
		if (!isDragging) break;

		dragEnd.x = LOWORD(lParam);
		dragEnd.y = HIWORD(lParam);
		
		if (dragStart.x == dragEnd.x && dragStart.y == dragEnd.y) {
			PixelToCell(dragStart.x, dragStart.y, &r, &c);
			OpenCell(hWnd, r, c);
		}

		isDragging = STOP_DRAGGING;

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_RBUTTONDOWN:
		mx = LOWORD(lParam);
		my = HIWORD(lParam);
		PixelToCell(mx, my, &r, &c);

		if (board[r][c].isOpen == CLOSE)
			board[r][c].isFlagged = !board[r][c].isFlagged;

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_TIMER:
		if (wParam == TIMER_HINT) {
			HideHint();
			KillTimer(hWnd, TIMER_HINT);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam == 'q' || wParam == 'Q')
			DestroyWindow(hWnd);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_COMMAND:
		switch (wParam) {
		case ID_GAME_START:
			InitBoard();
			score = 0;
			showScore = 0;
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		case ID_GAME_END:
			firstResult = MessageBox(hWnd, L"게임을 종료하시겠습니까?", L"종료", MB_OKCANCEL);
			if (firstResult == IDOK) {
				secondResult = MessageBox(hWnd, L"정말??", L"나가지 마", MB_OKCANCEL);
				if (secondResult == IDOK) {
					MessageBox(hWnd, L"너무하다 실망이야.", IDI_EXCLAMATION, MB_OK);
					DestroyWindow(hWnd);
				}
				else
					MessageBox(hWnd, L"잘했어", L"어서 와", MB_OK);
			}
			break;
		case ID_GAME_HINT:
			ShowHint(hWnd);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		case ID_GAME_SCORE:
			CheckAllSets(hWnd);
			showScore = 1;
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		oldBitMap = (HBITMAP)SelectObject(mDC, hBitmap);
		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		DrawBoard(mDC, cellSize);
		DrawCompletedPies(mDC);
		if (showScore) DrawScore(mDC);

		BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldBitMap);
		DeleteObject(hBitmap);
		DeleteDC(mDC);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		KillTimer(hWnd, TIMER_HINT);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}