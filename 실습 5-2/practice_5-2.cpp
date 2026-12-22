#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>
#include "resource.h"

#define MAX_DIV 5
#define ANIM_TIMER_ID 1
#define ANIM_STEP 15
#define ANIM_INTERVAL 16

int WndWidth, WndHeight;

typedef enum { STATE_IDEL, STATE_PLAYING, STATE_FULL_VIEW, STATE_END } GameStateEnum;
typedef enum { DIVIDE_NORMAL, DIVIDE_V, DIVIDE_H } DivideMode;

typedef struct {
	int pieceIndex;
	BOOL isVisible;
} PuzzleCell;

typedef struct {
	HBITMAP hBitmap[2];
	BITMAP bmp[2];
	int currentImage;
	int imgWidth, imgHeight;

	int divN;
	int rows, cols;
	PuzzleCell board[MAX_DIV][MAX_DIV];
	int emptyRow[MAX_DIV * MAX_DIV], emptyCol[MAX_DIV * MAX_DIV];
	int emptyCount;

	GameStateEnum gameState;
	DivideMode divideMode;

	BOOL isAnimating;
	int animRow, animCol;
	int animDx, animDy;
	int animTargetDx, animTargetDy;
	int animDirRow, animDirCol;

	BOOL isDragging;
	int dragStartX, dragStartY;
	int dragCurX, dragCurY;
	int dragRow, dragCol;

	int hiddenPieces[MAX_DIV * MAX_DIV];
	int hiddenCount;
} GameState;

GameState g_game;
HINSTANCE g_hInst;
HWND g_hWnd;

// 초기 설정
void LoadImages() {
	g_game.hBitmap[0] = (HBITMAP)LoadImage(NULL, L"짜앙구.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
	g_game.hBitmap[1] = (HBITMAP)LoadImage(NULL, L"강아지짤.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

	for (int i = 0; i < 2; i++) {
		if (g_game.hBitmap[i])
			GetObject(g_game.hBitmap[i], sizeof(BITMAP), &g_game.bmp[i]);
	}
}

void InitBoard() {
	switch (g_game.divideMode) {
	case DIVIDE_NORMAL: g_game.rows = g_game.divN; g_game.cols = g_game.divN; break;
	case DIVIDE_V: g_game.rows = 1; g_game.cols = g_game.divN; break;
	case DIVIDE_H: g_game.rows = g_game.divN; g_game.cols = 1; break;
	}

	int total = g_game.rows * g_game.cols;
	for (int i = 0; i < g_game.rows; i++) {
		for (int j = 0; j < g_game.cols; j++) {
			int idx = i * g_game.cols + j;
			if (g_game.divideMode == DIVIDE_NORMAL && idx == total - 1)
				g_game.board[i][j].pieceIndex = -1;
			else
				g_game.board[i][j].pieceIndex = idx;
			g_game.board[i][j].isVisible = TRUE;
		}
	}

	if (g_game.divideMode == DIVIDE_NORMAL) {
		g_game.emptyRow[0] = g_game.rows - 1;
		g_game.emptyCol[0] = g_game.cols - 1;
		g_game.emptyCount = 1;
	}
	else {
		g_game.emptyRow[0] = -1;
		g_game.emptyCol[0] = -1;
	}
}

void InitGame() {
	memset(&g_game, 0, sizeof(GameState));
	g_game.currentImage = 0;
	g_game.divN = 3;
	g_game.gameState = STATE_IDEL;
	g_game.divideMode = DIVIDE_NORMAL;
	g_game.imgWidth = g_game.bmp[0].bmWidth;
	g_game.imgHeight = g_game.bmp[0].bmHeight;
	LoadImages();
	InitBoard();
}

void ResetBoard() {
	if (g_game.isAnimating) {
		KillTimer(g_hWnd, ANIM_TIMER_ID);
		g_game.isAnimating = FALSE;
	}

	g_game.isDragging = FALSE;
	g_game.hiddenCount = 0;
	g_game.gameState = STATE_IDEL;

	g_game.imgWidth = g_game.bmp[g_game.currentImage].bmWidth;
	g_game.imgHeight = g_game.bmp[g_game.currentImage].bmHeight;

	InitBoard();
	InvalidateRect(g_hWnd, NULL, TRUE);
}

// 게임 로직
BOOL IsEmptyCell(int row, int col) {
	for (int i = 0; i < g_game.emptyCount; i++)
		if (g_game.emptyRow[i] == row && g_game.emptyCol[i] == col)
			return TRUE;
	return FALSE;
}

void ShuffleBoard() {
	for (int i = g_game.rows * g_game.cols - 1; i > 0; i--) {
		int j = rand() % (i + 1);
		int r1 = i / g_game.cols, c1 = i % g_game.cols;
		int r2 = j / g_game.cols, c2 = j % g_game.cols;

		int temp = g_game.board[r1][c1].pieceIndex;
		g_game.board[r1][c1].pieceIndex = g_game.board[r2][c2].pieceIndex;
		g_game.board[r2][c2].pieceIndex = temp;
	}
	for (int i = 0; i < g_game.rows; i++) {
		for (int j = 0; j < g_game.cols; j++) {
			if (g_game.board[i][j].pieceIndex == -1) {
				g_game.emptyRow[0] = i;
				g_game.emptyCol[0] = j;
				g_game.emptyCount = 1;
			}
		}
	}
}

BOOL IsSolved() {
	int total = g_game.rows * g_game.cols;

	for (int i = 0; i < g_game.rows; i++) {
		for (int j = 0; j < g_game.cols; j++) {
			int idx = i * g_game.cols + j;
			int piece = g_game.board[i][j].pieceIndex;
			BOOL visible = g_game.board[i][j].isVisible;

			if (piece == -1 || !visible) continue;
			if (piece != idx) return FALSE;
		}
	}

	return TRUE;
}

void MovePiece(int row, int col, int dRow, int dCol) {
	int targetRow = row + dRow;
	int targetCol = col + dCol;

	int temp = g_game.board[row][col].pieceIndex;
	g_game.board[row][col].pieceIndex = g_game.board[targetRow][targetCol].pieceIndex;
	g_game.board[targetRow][targetCol].pieceIndex = temp;

	BOOL tempVis = g_game.board[row][col].isVisible;
	g_game.board[row][col].isVisible = g_game.board[targetRow][targetCol].isVisible;
	g_game.board[targetRow][targetCol].isVisible = tempVis;

	for (int i = 0; i < g_game.emptyCount; i++) {
		if (g_game.emptyRow[i] == targetRow && g_game.emptyCol[i] == targetCol) {
			g_game.emptyRow[i] = row;
			g_game.emptyCol[i] = col;
			break;
		}
	}

	if (IsSolved()) {
		MessageBox(g_hWnd, L"퍼즐 완성!", L"게임 종료", MB_OK);
		g_game.gameState = STATE_END;
	}

	InvalidateRect(g_hWnd, NULL, TRUE);
}

void SwapPieces(int r1, int c1, int r2, int c2) {
	int temp = g_game.board[r1][c1].pieceIndex;
	g_game.board[r1][c1].pieceIndex = g_game.board[r2][c2].pieceIndex;
	g_game.board[r2][c2].pieceIndex = temp;

	/*BOOL tempVis = g_game.board[r1][c1].isVisible;
	g_game.board[r1][c1].isVisible = g_game.board[r2][c2].isVisible;
	g_game.board[r2][c2].isVisible = tempVis;*/
}

// 렌더링
void RenderPiece(HDC hDC, int row, int col, int offsetX, int offsetY) {
	int piece = g_game.board[row][col].pieceIndex;

	int srcCol = piece % g_game.cols;
	int srcRow = piece / g_game.cols;
	int srcX = srcCol * (g_game.imgWidth / g_game.cols);
	int srcY = srcRow * (g_game.imgHeight / g_game.rows);
	int srcW = g_game.imgWidth / g_game.cols;
	int srcH = g_game.imgHeight / g_game.rows;

	int cellW = WndWidth / g_game.cols;
	int cellH = WndHeight / g_game.rows;
	int dstX = col * cellW + offsetX;
	int dstY = row * cellH + offsetY;

	HDC imgDC = CreateCompatibleDC(hDC);
	SelectObject(imgDC, g_game.hBitmap[g_game.currentImage]);
	StretchBlt(hDC, dstX, dstY, cellW, cellH, imgDC, srcX, srcY, srcW, srcH, SRCCOPY);
	DeleteDC(imgDC);
}

void RenderFullImage(HDC hDC, HWND hWnd) {
	BITMAP* b = &g_game.bmp[g_game.currentImage];
	HBITMAP hBmp = g_game.hBitmap[g_game.currentImage];
	if (!hBmp) return;

	HDC imgDC = CreateCompatibleDC(hDC);
	SelectObject(imgDC, hBmp);
	StretchBlt(hDC, 0, 0, WndWidth, WndHeight, imgDC, 0, 0, b->bmWidth, b->bmHeight, SRCCOPY);
	DeleteDC(imgDC);
}

void RenderBoard(HDC hDC, HWND hWnd) {
	HBITMAP hBmp = g_game.hBitmap[g_game.currentImage];
	if (!hBmp) return;

	if (g_game.gameState == STATE_IDEL) {
		RenderFullImage(hDC, hWnd);
	}
	else {
		int cellW = WndWidth / g_game.cols;
		int cellH = WndHeight / g_game.rows;

		for (int i = 0; i < g_game.rows; i++) {
			for (int j = 0; j < g_game.cols; j++) {
				if (g_game.board[i][j].pieceIndex == -1) continue;
				if (!g_game.board[i][j].isVisible) continue;

				if (g_game.isAnimating && i == g_game.animRow && j == g_game.animCol) {
					RenderPiece(hDC, i, j, g_game.animDx, g_game.animDy);
				}
				else if (g_game.isDragging && i == g_game.dragRow && j == g_game.dragCol) {
					int offsetX = g_game.dragCurX - g_game.dragCol * cellW - cellW / 2;
					int offsetY = g_game.dragCurY - g_game.dragRow * cellH - cellH / 2;
					RenderPiece(hDC, i, j, offsetX, offsetY);
				}
				else
					RenderPiece(hDC, i, j, 0, 0);
			}
		}
	}
}

// 메뉴
void HandleMenu(HWND hWnd, int menuId) {
	switch (menuId) {
	case ID_PIC_1:
		if (g_game.currentImage != 0) {
			g_game.currentImage = 0;
			g_game.divideMode = DIVIDE_NORMAL;
			ResetBoard();
		}
		break;
	case ID_PIC_2:
		if (g_game.currentImage != 1) {
			g_game.currentImage = 1;
			g_game.divideMode = DIVIDE_NORMAL;
			ResetBoard();
		}
		break;
	case ID_PIC_DIV_3: g_game.divN = 3; g_game.divideMode = DIVIDE_NORMAL; ResetBoard(); break;
	case ID_PIC_DIV_4: g_game.divN = 4; g_game.divideMode = DIVIDE_NORMAL; ResetBoard(); break;
	case ID_PIC_DIV_5: g_game.divN = 5; g_game.divideMode = DIVIDE_NORMAL; ResetBoard(); break;
	case ID_GAME_START:
		ShuffleBoard();
		g_game.gameState = STATE_PLAYING;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case ID_GAME_SHOWPIC:
		g_game.gameState = STATE_FULL_VIEW;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case ID_GAME_END:
		g_game.gameState = STATE_END;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
}

// 애니메이션
void StartSlideAnim(int row, int col, int dRow, int dCol) {
	int cellW = WndWidth / g_game.cols;
	int cellH = WndHeight / g_game.rows;

	g_game.isAnimating = TRUE;
	g_game.animRow = row;
	g_game.animCol = col;
	g_game.animDirRow = dRow;
	g_game.animDirCol = dCol;
	g_game.animDx = 0;
	g_game.animDy = 0;
	g_game.animTargetDx = dCol * cellW;
	g_game.animTargetDy = dRow * cellH;

	SetTimer(g_hWnd, ANIM_TIMER_ID, ANIM_INTERVAL, NULL);
}

void StartSwapAnim(int r1, int c1, int r2, int c2) {
	int cellW = WndWidth / g_game.cols;
	int cellH = WndHeight / g_game.rows;

	SwapPieces(r1, c1, r2, c2);

	g_game.isAnimating = TRUE;
	g_game.animRow = r2;
	g_game.animCol = c2;
	g_game.animDirRow = r1 - r2;
	g_game.animDirCol = c1 - c2;
	g_game.animDx = (c2 - c1) * cellW;
	g_game.animDy = (r2 - r1) * cellH;
	g_game.animTargetDx = 0;
	g_game.animTargetDy = 0;

	SetTimer(g_hWnd, ANIM_TIMER_ID, ANIM_INTERVAL, NULL);
}

void OnTimerAnim(HWND hWnd) {
	if (g_game.animTargetDx == 0 && g_game.animTargetDy == 0) {
		if (g_game.animDx > 0) g_game.animDx -= ANIM_STEP;
		else if (g_game.animDx < 0) g_game.animDx += ANIM_STEP;

		if (g_game.animDy > 0) g_game.animDy -= ANIM_STEP;
		else if (g_game.animDy < 0) g_game.animDy += ANIM_STEP;

		if (abs(g_game.animDx) < ANIM_STEP) g_game.animDx = 0;
		if (abs(g_game.animDy) < ANIM_STEP) g_game.animDy = 0;

		if (g_game.animDx == 0 && g_game.animDy == 0) {
			KillTimer(hWnd, ANIM_TIMER_ID);
			g_game.isAnimating = FALSE;

			InvalidateRect(hWnd, NULL, FALSE);
		}
		else {
			InvalidateRect(hWnd, NULL, FALSE);
		}
		return;
	}

	// 일반 슬라이드 애니메이션
	if (g_game.animTargetDx != 0)
		g_game.animDx += (g_game.animTargetDx > 0) ? ANIM_STEP : -ANIM_STEP;
	if (g_game.animTargetDy != 0)
		g_game.animDy += (g_game.animTargetDy > 0) ? ANIM_STEP : -ANIM_STEP;

	if (abs(g_game.animDx) > abs(g_game.animTargetDx)) g_game.animDx = g_game.animTargetDx;
	if (abs(g_game.animDy) > abs(g_game.animTargetDy)) g_game.animDy = g_game.animTargetDy;

	BOOL doneX = (g_game.animTargetDx == 0) || (g_game.animDx == g_game.animTargetDx);
	BOOL doneY = (g_game.animTargetDy == 0) || (g_game.animDy == g_game.animTargetDy);

	if (doneX && doneY) {
		KillTimer(hWnd, ANIM_TIMER_ID);
		g_game.isAnimating = FALSE;
		g_game.animDx = 0;
		g_game.animDy = 0;
		MovePiece(g_game.animRow, g_game.animCol,
			g_game.animDirRow, g_game.animDirCol);
		return;
	}

	InvalidateRect(hWnd, NULL, FALSE);
}

// 키보드/마우스 입력
void HandleKey(HWND hWnd, int key) {
	switch (key) {
	case 'Q': DestroyWindow(hWnd); break;
	case 'S': HandleMenu(hWnd, ID_GAME_START); break;
	case 'F': HandleMenu(hWnd, ID_GAME_SHOWPIC); break;
	case 'V':
		g_game.divideMode = DIVIDE_V;
		g_game.imgWidth = g_game.bmp[g_game.currentImage].bmWidth;
		g_game.imgHeight = g_game.bmp[g_game.currentImage].bmHeight;
		InitBoard();
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case 'H':
		g_game.divideMode = DIVIDE_H;
		g_game.imgWidth = g_game.bmp[g_game.currentImage].bmWidth;
		g_game.imgHeight = g_game.bmp[g_game.currentImage].bmHeight;
		InitBoard();
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
}

void HandleLButtonDown(HWND hWnd, int x, int y) {
	if (g_game.gameState != STATE_PLAYING) return;
	if (g_game.isAnimating) return;

	int row = y / (WndHeight / g_game.rows);
	int col = x / (WndWidth / g_game.cols);

	if (row >= g_game.rows || col >= g_game.cols) return;
	if (g_game.board[row][col].pieceIndex == -1) return;
	if (!g_game.board[row][col].isVisible) return;

	g_game.isDragging = TRUE;
	g_game.dragStartX = x;
	g_game.dragStartY = y;
	g_game.dragCurX = x;
	g_game.dragCurY = y;
	g_game.dragRow = row;
	g_game.dragCol = col;
}

void HandleMouseMove(HWND hWnd, int x, int y) {
	if (!g_game.isDragging) return;

	g_game.dragCurX = x;
	g_game.dragCurY = y;

	if (g_game.divideMode == DIVIDE_V || g_game.divideMode == DIVIDE_H)
		InvalidateRect(hWnd, NULL, FALSE);
}

void HandleLButtonUp(HWND hWnd, int x, int y) {
	if (!g_game.isDragging) return;

	int dx = x - g_game.dragStartX;
	int dy = y - g_game.dragStartY;

	if (abs(dx) >= 10 || abs(dy) >= 10) {
		int dRow = 0, dCol = 0;
		if (abs(dx) > abs(dy))
			dCol = (dx > 0) ? 1 : -1;
		else
			dRow = (dy > 0) ? 1 : -1;

		int targetRow = g_game.dragRow + dRow;
		int targetCol = g_game.dragCol + dCol;

		if (g_game.divideMode == DIVIDE_NORMAL) {
			if (IsEmptyCell(targetRow, targetCol)) {
				g_game.isDragging = FALSE;
				StartSlideAnim(g_game.dragRow, g_game.dragCol, dRow, dCol);
				return;
			}
		}
		else {
			if (targetRow >= 0 && targetRow < g_game.rows && targetCol >= 0 && targetCol < g_game.cols) {
				if (g_game.board[g_game.dragRow][g_game.dragCol].isVisible && g_game.board[g_game.dragRow][g_game.dragCol].pieceIndex != -1) {
					if (!(g_game.divideMode == DIVIDE_V && targetRow != g_game.dragRow) && !(g_game.divideMode == DIVIDE_H && targetCol != g_game.dragCol)) {
						g_game.isDragging = FALSE;

						SwapPieces(g_game.dragRow, g_game.dragCol, targetRow, targetCol);
						InvalidateRect(hWnd, NULL, FALSE);
						return;
					}
				}
			}
		}
	}

	g_game.isDragging = FALSE;
	InvalidateRect(hWnd, NULL, FALSE);
}

void HandleLButtonDblClk(HWND hWnd, int x, int y) {
	if (g_game.gameState != STATE_PLAYING) return;
	if (g_game.isAnimating) return;
	if (g_game.emptyCount == 0) return;

	int row = y / (WndHeight / g_game.rows);
	int col = x / (WndWidth / g_game.cols);

	if (row < 0 || row >= g_game.rows || col < 0 || col >= g_game.cols) return;
	if (g_game.board[row][col].pieceIndex == -1) return;

	int temp = g_game.board[row][col].pieceIndex;
	g_game.board[row][col].pieceIndex = g_game.board[g_game.emptyRow[0]][g_game.emptyCol[0]].pieceIndex;
	g_game.board[g_game.emptyRow[0]][g_game.emptyCol[0]].pieceIndex = temp;

	g_game.emptyRow[0] = row;
	g_game.emptyCol[0] = col;

	if (IsSolved()) {
		MessageBox(g_hWnd, L"퍼즐 완성!", L"게임 종료", MB_OK);
		g_game.gameState = STATE_END;
	}

	InvalidateRect(g_hWnd, NULL, FALSE);
}

void HandleRButtonDown(HWND hWnd, int x, int y) {
	if (g_game.gameState != STATE_PLAYING) return;
	if (g_game.isAnimating) return;

	int row = y / (WndHeight / g_game.rows);
	int col = x / (WndWidth / g_game.cols);

	if (row < 0 || row >= g_game.rows || col < 0 || col >= g_game.cols) return;

	if (g_game.board[row][col].pieceIndex != -1 && g_game.board[row][col].isVisible) {
		g_game.hiddenPieces[g_game.hiddenCount++] = g_game.board[row][col].pieceIndex;
		g_game.board[row][col].isVisible = FALSE;
		g_game.emptyRow[g_game.emptyCount] = row;
		g_game.emptyCol[g_game.emptyCount] = col;
		g_game.emptyCount++;
	}
	else if (g_game.board[row][col].pieceIndex == -1 || !g_game.board[row][col].isVisible) {
		if (g_game.hiddenCount == 0) {
			MessageBox(g_hWnd, L"추가할 퍼즐이 없습니다.", L"error", MB_OK);
			return;
		}
		g_game.board[row][col].pieceIndex = g_game.hiddenPieces[--g_game.hiddenCount];
		g_game.board[row][col].isVisible = TRUE;

		for (int i = 0; i < g_game.emptyCount; i++) {
			if (g_game.emptyRow[i] == row && g_game.emptyCol[i] == col) {
				g_game.emptyRow[i] = g_game.emptyRow[g_game.emptyCount - 1];
				g_game.emptyCol[i] = g_game.emptyCol[g_game.emptyCount - 1];
				g_game.emptyCount--;
				break;
			}
		}

		if (IsSolved()) {
			MessageBox(g_hWnd, L"퍼즐 완성!", L"게임 종료", MB_OK);
			g_game.gameState = STATE_END;
		}
	}

	InvalidateRect(g_hWnd, NULL, FALSE);
}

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
	WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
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
	HBITMAP mBitmap, oldBitmap;
	RECT rt;
	
	GetClientRect(hWnd, &rt);
	WndWidth = rt.right - rt.left;
	WndHeight = rt.bottom - rt.top;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));
		g_hWnd = hWnd;
		InitGame();

		break;
	case WM_KEYDOWN:
		HandleKey(hWnd, (int)wParam);
		break;
	case WM_LBUTTONDOWN:
		HandleLButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
		break;
	case WM_MOUSEMOVE:
		HandleMouseMove(hWnd, LOWORD(lParam), HIWORD(lParam));
		break;
	case WM_LBUTTONUP:
		HandleLButtonUp(hWnd, LOWORD(lParam), HIWORD(lParam));
		break;
	case WM_LBUTTONDBLCLK:
		HandleLButtonDblClk(hWnd, LOWORD(lParam), HIWORD(lParam));
		break;
	case WM_RBUTTONDOWN:
		HandleRButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
		break;
	case WM_TIMER:
		if (wParam == ANIM_TIMER_ID) OnTimerAnim(hWnd);
		break;
	case WM_COMMAND:
		HandleMenu(hWnd, LOWORD(wParam));
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);

		mDC = CreateCompatibleDC(hDC);
		mBitmap = CreateCompatibleBitmap(hDC, WndWidth, WndHeight);
		oldBitmap = (HBITMAP)SelectObject(mDC, mBitmap);

		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		if (g_game.gameState == STATE_FULL_VIEW)
			RenderFullImage(mDC, hWnd);
		else
			RenderBoard(mDC, hWnd);

		BitBlt(hDC, 0, 0, WndWidth, WndHeight, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldBitmap);
		DeleteObject(mBitmap);
		DeleteDC(mDC);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		for (int i = 0; i < 2; i++) {
			if (g_game.hBitmap[i])
				DeleteObject(g_game.hBitmap[i]);
		}
		KillTimer(hWnd, ANIM_TIMER_ID);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}