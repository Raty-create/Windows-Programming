#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <math.h>

#define ROW 30
#define COL 30
#define CELL 30
#define ENEMYLIMIT 10
#define BULLETLIMIT 5
#define ITEMLIMIT 10

enum { INACTIVE, ACTIVE };

int WndHeight, WndWidth, cellSize, cx, cy, s;
HPEN hPen, oldPen;

typedef struct {
	int x, y;
	int dirX, dirY;
	COLORREF color;
	int size;
	int active;
	int type;
	int pierce;
} Shape;

Shape player, enemy[ENEMYLIMIT], bullet[BULLETLIMIT], item[ITEMLIMIT];

int currentBullet = BULLETLIMIT;
int enemySpeed = 100;
int pierceBuff = INACTIVE;
int bulletSpeed = 50;

WCHAR buffMsg[4][64];
int buffCnt = 0;

void DrawBoard(HDC mDC, int cellSize) {
	HPEN gridPen, oldPen;

	gridPen = CreatePen(PS_SOLID, 1, RGB(150, 150, 150));
	oldPen = (HPEN)SelectObject(mDC, gridPen);

	for (int y = 0; y < COL; y++) {
		for (int x = 0; x < ROW; x++)
			Rectangle(mDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);
	}

	SelectObject(mDC, oldPen);
	DeleteObject(gridPen);
}

void PlayerSet() {
	player.x = rand() % COL;
	player.y = rand() % ROW;
	player.dirX = 1;
	player.dirY = 0;
	player.color = RGB(180, 180, 180);
	player.size = cellSize * 4;
	player.pierce = INACTIVE;
}

void EnemySet() {
	int overlap;
	for (int i = 0; i < ENEMYLIMIT; i++) {
		do {
			overlap = 0;

			enemy[i].x = rand() % COL;
			enemy[i].y = rand() % ROW;

			if (enemy[i].x == player.x && enemy[i].y == player.y) {
				overlap = 1;
				break;
			}
		} while (overlap);

		int startDir = rand() % 4;
		if (startDir == 0) {
			enemy[i].dirX = -1;
			enemy[i].dirY = 0;
		}
		else if (startDir == 1) {
			enemy[i].dirX = 0;
			enemy[i].dirY = 1;
		}
		else if (startDir == 2) {
			enemy[i].dirX = 1;
			enemy[i].dirY = 0;
		}
		else if (startDir == 3) {
			enemy[i].dirX = 0;
			enemy[i].dirY = -1;
		}

		enemy[i].color = RGB(209, 59, 29);
		enemy[i].size = cellSize * 3;
		enemy[i].active = ACTIVE;
	}
}

void BulletSet(int idx) {
	bullet[idx].x = player.x;
	bullet[idx].y = player.y;
	bullet[idx].dirX = player.dirX;
	bullet[idx].dirY = player.dirY;
	bullet[idx].color = RGB(204, 204, 49);
	bullet[idx].size = cellSize * 3;
	bullet[idx].active = ACTIVE;
	bullet[idx].pierce = pierceBuff;
}

void ItemSet(int idx) {
	item[idx].x = enemy[idx].x;
	item[idx].y = enemy[idx].y;
	item[idx].color = RGB(33, 196, 178);
	item[idx].size = cellSize * 3;
	item[idx].active = ACTIVE;
	item[idx].type = rand() % 4;
}

void DrawPlayer(HDC mDC) {
	cx = player.x * cellSize + cellSize / 2;
	cy = player.y * cellSize + cellSize / 2;
	s = (cellSize / 2) * player.size / 100;

	SelectObject(mDC, GetStockObject(DC_BRUSH));
	SetDCBrushColor(mDC, player.color);

	Ellipse(mDC, cx - s, cy - s, cx + s, cy + s);
}

void DrawEnemy(HDC mDC) {
	for (int i = 0; i < ENEMYLIMIT; i++) {
		if (!enemy[i].active) continue;

		cx = enemy[i].x * cellSize + cellSize / 2;
		cy = enemy[i].y * cellSize + cellSize / 2;
		s = (cellSize / 2) * enemy[i].size / 100;

		hPen = CreatePen(PS_SOLID, 1, enemy[i].color);
		oldPen = (HPEN)SelectObject(mDC, hPen);
		SelectObject(mDC, GetStockObject(DC_BRUSH));
		SetDCBrushColor(mDC, enemy[i].color);

		Ellipse(mDC, cx - s, cy - s, cx + s, cy + s);

		SelectObject(mDC, oldPen);
		DeleteObject(hPen);
	}
}

void DrawBullet(HDC mDC) {
	for (int i = 0; i < BULLETLIMIT; i++) {
		if (!bullet[i].active) continue;

		cx = bullet[i].x * cellSize + cellSize / 2;
		cy = bullet[i].y * cellSize + cellSize / 2;
		s = (cellSize / 2) * bullet[i].size / 100;

		hPen = CreatePen(PS_SOLID, 1, bullet[i].color);
		oldPen = (HPEN)SelectObject(mDC, hPen);
		SelectObject(mDC, GetStockObject(DC_BRUSH));
		SetDCBrushColor(mDC, bullet[i].color);

		Ellipse(mDC, cx - s, cy - s, cx + s, cy + s);

		SelectObject(mDC, oldPen);
		DeleteObject(hPen);
	}
}

void DrawItem(HDC mDC) {
	for (int i = 0; i < ITEMLIMIT; i++) {
		if (!item[i].active) continue;

		cx = item[i].x * cellSize + cellSize / 2;
		cy = item[i].y * cellSize + cellSize / 2;
		s = (cellSize / 2) * item[i].size / 100;

		hPen = CreatePen(PS_SOLID, 1, item[i].color);
		oldPen = (HPEN)SelectObject(mDC, hPen);
		SelectObject(mDC, GetStockObject(DC_BRUSH));
		SetDCBrushColor(mDC, item[i].color);

		POINT pentagon[5];

		for (int i = 0; i < 5; i++) {
			double angle = (2 * 3.14159 / 5) * i - 3.14159 / 2;

			pentagon[i].x = cx + (int)(cos(angle) * s);
			pentagon[i].y = cy + (int)(sin(angle) * s);
		}

		Polygon(mDC, pentagon, 5);

		SelectObject(mDC, oldPen);
		DeleteObject(hPen);
	}
}

void MovePlayer(int mode) {
	if (mode == 0) player.x--;
	else if (mode == 1) player.y++;
	else if (mode == 2) player.x++;
	else if (mode == 3) player.y--;

	int nx = player.x;
	int ny = player.y;

	if (nx < 0) player.x = 0;
	else if (nx >= COL) player.x = COL - 1;
	else if (ny < 0) player.y = 0;
	else if (ny >= ROW) player.y = ROW - 1;
}

void MoveEnemy() {
	for (int i = 0; i < ENEMYLIMIT; i++) {
		if (!enemy[i].active) continue;

		enemy[i].x += enemy[i].dirX;
		enemy[i].y += enemy[i].dirY;

		int nEx = enemy[i].x + enemy[i].dirX;
		int nEy = enemy[i].y + enemy[i].dirY;

		if (nEx < 0) enemy[i].dirX *= -1;
		else if (nEx >= COL) enemy[i].dirX *= -1;
		else if (nEy < 0) enemy[i].dirY *= -1;
		else if (nEy >= ROW) enemy[i].dirY *= -1;

		if (enemy[i].x == player.x && enemy[i].y == player.y)
			if (!player.pierce)
				PostQuitMessage(0);
	}
}

void MoveBullet() {
	for (int i = 0; i < BULLETLIMIT; i++) {
		if (!bullet[i].active) continue;

		bullet[i].x += bullet[i].dirX;
		bullet[i].y += bullet[i].dirY;

		if (bullet[i].x < 0 || bullet[i].x >= COL || bullet[i].y < 0 || bullet[i].y >= ROW) bullet[i].active = INACTIVE;
	}
}

int FireBullet() {
	if (currentBullet <= 0) return INACTIVE;

	for (int i = 0; i < BULLETLIMIT; i++) {
		if (!bullet[i].active) {
			BulletSet(i);
			currentBullet--;
			return ACTIVE;
		}
	}

	return INACTIVE;
}

void CheckBulletHit() {
	for (int i = 0; i < BULLETLIMIT; i++) {
		if (!bullet[i].active) continue;

		for (int j = 0; j < ENEMYLIMIT; j++) {
			if (!enemy[j].active) continue;

			int hit = 0;

			if (bullet[i].x == enemy[j].x && bullet[i].y == enemy[j].y)
				hit = 1;

			int prevBx = bullet[i].x - bullet[i].dirX;
			int prevBy = bullet[i].y - bullet[i].dirY;
			int prevEx = enemy[j].x - enemy[j].dirX;
			int prevEy = enemy[j].y - enemy[j].dirY;

			if (prevBx == enemy[j].x && prevBy == enemy[j].y && prevEx == bullet[i].x && prevEy == bullet[i].y)
				hit = 1;

			if (hit) {
				if (!bullet[i].pierce)
					bullet[i].active = INACTIVE;
				enemy[j].active = INACTIVE;

				ItemSet(j);

				break;
			}
		}
	}
}

void Reload() {
	currentBullet = BULLETLIMIT;
}

int CheckItemPickUp() {
	for (int i = 0; i < ITEMLIMIT; i++) {
		if (!item[i].active) continue;

		int hit = 0;

		if (item[i].x == player.x && item[i].y == player.y)
			hit = 1;

		int prevPx = player.x - player.dirX;
		int prevPy = player.y - player.dirY;

		if (item[i].x == prevPx && item[i].y == prevPy)
			hit = 1;

		if (hit) {
			item[i].active = INACTIVE;

			return item[i].type;
		}
	}

	return -1;
}

void RemoveBuff(const WCHAR* msg) {
	for (int i = 0; i < buffCnt; i++) {
		if (lstrcmp(buffMsg[i], msg) == 0) {
			for (int j = i; j < buffCnt - 1; j++)
				lstrcpy(buffMsg[j], buffMsg[j + 1]);
			buffCnt--;
			return;
		}
	}
}

void DrawBuffStatus(HDC mDC) {
	cx = player.x * cellSize + cellSize / 2;
	cy = player.y * cellSize + cellSize / 2;
	s = (cellSize / 2) * player.size / 30;

	SetTextColor(mDC, RGB(255, 255, 0));
	SetBkColor(mDC, RGB(150, 150, 150));

	WCHAR msg[64];
	int lineHeight = 20;

	for (int i = 0; i < buffCnt; i++) {
		SIZE textSize;
		GetTextExtentPoint32(mDC, buffMsg[i], lstrlen(buffMsg[i]), &textSize);

		int textX = cx - textSize.cx / 2;
		int textY = cy - s - (lineHeight * i);

		TextOut(mDC, textX, textY, buffMsg[i], lstrlen(buffMsg[i]));
	}
}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Game";
LPCTSTR lpszWindowName = L"My Game";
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
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW | WS_VSCROLL, 0, 0, 1024, 768, NULL, (HMENU)NULL, hInstance, NULL);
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

	RECT rt;
	GetClientRect(hWnd, &rt);

	WndHeight = rt.bottom - rt.top;
	WndWidth = rt.right - rt.left;

	cellSize = min(WndHeight, WndWidth) / CELL;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		PlayerSet();
		EnemySet();
		SetTimer(hWnd, 1, enemySpeed, NULL);

		break;
	case WM_TIMER:
		if (wParam == 1) {
			MoveEnemy();
			CheckBulletHit();
		}
		if (wParam == 2) {
			MoveBullet();
			CheckBulletHit();
		}
		if (wParam == 3) {
			pierceBuff = INACTIVE;
			RemoveBuff(L"[총알 관통 버프 활성화]");
			KillTimer(hWnd, 3);
		}
		if (wParam == 4) {
			bulletSpeed = 50;
			RemoveBuff(L"[총알 속도 버프 활성화]");
			KillTimer(hWnd, 4);
		}
		if (wParam == 5) {
			enemySpeed = 100;
			SetTimer(hWnd, 1, enemySpeed, NULL);
			RemoveBuff(L"[적 이동 속도 감소]");
			KillTimer(hWnd, 5);
		}
		if (wParam == 6) {
			player.pierce = INACTIVE;
			RemoveBuff(L"[3초 무적 활성화]");
			KillTimer(hWnd, 6);
		}
		{
			int picked = CheckItemPickUp();
			// 총알 관통
			if (picked == 0) {
				lstrcpy(buffMsg[buffCnt++], L"[총알 관통 버프 활성화]");
				pierceBuff = ACTIVE;
				SetTimer(hWnd, 3, 3000, NULL);
			}
			// 총알 속도 증가
			else if (picked == 1) {
				lstrcpy(buffMsg[buffCnt++], L"[총알 속도 버프 활성화]");
				bulletSpeed = 20;
				SetTimer(hWnd, 2, bulletSpeed, NULL);
				SetTimer(hWnd, 4, 3000, NULL);
			}
			// Enemy 속도 감소
			else if (picked == 2) {
				lstrcpy(buffMsg[buffCnt++], L"[적 이동 속도 감소]");
				enemySpeed = 150;
				SetTimer(hWnd, 1, enemySpeed, NULL);
				SetTimer(hWnd, 5, 3000, NULL);
			}
			// 3초 무적
			else if (picked == 3) {
				lstrcpy(buffMsg[buffCnt++], L"[3초 무적 활성화]");
				player.pierce = ACTIVE;
				SetTimer(hWnd, 6, 3000, NULL);
			}
		}
		InvalidateRect(hWnd, NULL, false);
		break;
	case WM_KEYDOWN:
		if (wParam == VK_LEFT) {
			player.dirX = -1;
			player.dirY = 0;
			MovePlayer(0);
		}
		else if (wParam == VK_DOWN) {
			player.dirX = 0;
			player.dirY = 1;
			MovePlayer(1);
		}
		else if (wParam == VK_RIGHT) {
			player.dirX = 1;
			player.dirY = 0;
			MovePlayer(2);
		}
		else if (wParam == VK_UP) {
			player.dirX = 0;
			player.dirY = -1;
			MovePlayer(3);
		}

		if (wParam == VK_SPACE) {
			if (FireBullet() == ACTIVE)
				SetTimer(hWnd, 2, bulletSpeed, NULL);
		}
		InvalidateRect(hWnd, NULL, false);
		break;
	case WM_CHAR:
		if (wParam == 'r' || wParam == 'R')
			Reload();
		else if (wParam == 'q' || wParam == 'Q')
			DestroyWindow(hWnd);

		InvalidateRect(hWnd, NULL, false);
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		SelectObject(mDC, (HBITMAP)hBitmap);
		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		DrawBoard(mDC, cellSize);
		DrawEnemy(mDC);
		DrawBullet(mDC);
		DrawItem(mDC);
		DrawPlayer(mDC);
		DrawBuffStatus(mDC);

		BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

		DeleteDC(mDC);
		DeleteObject(hBitmap);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		KillTimer(hWnd, 1);
		KillTimer(hWnd, 2);
		KillTimer(hWnd, 3);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}