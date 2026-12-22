#include <windows.h>
#include <tchar.h>
#include <time.h>
#include "resource.h"

#define ROW 3
#define COL 3
#define CELL 3

#define CELL_X(row) (row * cellSize)
#define CELL_Y(col) (col * cellSize)
#define CELL_CX(row) (row * cellSize + cellSize / 2)
#define CELL_CY(col) (col * cellSize + cellSize / 2)

#define CARLIMIT 8

#define TIMER_MOVE 1
#define TIMER_SIGNAL 2

#define CAR_MOVE_TIME 30
#define SIGNAL_TIME 5000
#define WAITINGTIME 500
#define WAITINGSIGNAL 3000

#define DIR_UP 0
#define DIR_DOWN 1
#define DIR_LEFT 2
#define DIR_RIGHT 3

#define DIR_DIAG_TOP_LEFT_CORNER 0
#define DIR_DIAG_TOP_RIGHT_CORNER 1
#define DIR_DIAG_BOTTOM_LEFT_CORNER 2
#define DIR_DIAG_BOTTOM_RIGHT_CORNER 3

#define RED 0
#define YELLOW 1
#define GREEN 2

#define CAR_STOPLINE_MARGIN_W 100
#define CAR_STOPLINE_MARGIN_H 100

#define SIGNAL_R (cellSize / 10)
#define SIGNAL_W (SIGNAL_R * 8)
#define SIGNAL_H (SIGNAL_R * 3)
#define TRFLT_MARGIN_W 5
#define TRFLT_MARGIN_H 5

#define PERSON_R (cellSize / 14)
#define PERSON_W (PERSON_R * 2)
#define PERSON_H (PERSON_R * 2)
#define PERSON_MARGIN_W 5
#define PERSON_MARGIN_H 5

#define GAP 50 // 앞차 유지 간격

enum { STOP, MOVE };
enum { END_WAITING, WAITING };
enum { NOT_CLICK, CLICK };

int WndWidth, WndHeight, cellSize;

HPEN hPen, oldPen, gridPen, oldGridPen;

// 자동차 구조체
typedef struct {
	float x, y;;
	float speed;
	int dir;
	int lane;
	COLORREF color;
	int width, height;
	int moving;
	DWORD waitStartTime;
	int waiting;
	int colliding;
} Car;

Car car[CARLIMIT];
int vStopLine, hStopLine;

// 신호등 구조체
typedef struct {
	int hState;
	int vState;
	BOOL autoMode;
	DWORD yellowStartTime;
	int yellowTarget;
} TrafficLight;

TrafficLight light;

// 신호등 시작 좌표
typedef struct {
	int x, y;
} SignalPos;

SignalPos vSignalPos;
SignalPos hSignalPos;

// 사람 구조체
typedef struct {
	float x, y;
	float speed;
	int crossing;
	int diagonal;
	int diagMoving;
	int dir;
	int waitForCars;
} Person;

Person person;

// 초기설정
void InitCars() {
	int carW = cellSize / 6;
	int carH = cellSize / 3;

	int downLaneX = CELL_CX(1) - cellSize / 6 - carW / 2;
	int upLaneX = CELL_CX(1) + cellSize / 8 - carW / 2;
	int leftLaneY = CELL_CY(1) - cellSize / 6 - carW / 2;
	int rightLaneY = CELL_CY(1) + cellSize / 8 - carW / 2;

	// DIR_DOWN
	car[0].x = downLaneX; car[0].y = CELL_Y(0);
	car[0].dir = DIR_DOWN; car[0].speed = 20.0f;

	car[1].x = downLaneX; car[1].y = CELL_Y(2);
	car[1].dir = DIR_DOWN; car[1].speed = 25.0f;

	// DIR_UP
	car[2].x = upLaneX; car[2].y = CELL_Y(3) - carH;
	car[2].dir = DIR_UP; car[2].speed = 20.0f;

	car[3].x = upLaneX; car[3].y = CELL_Y(1) - carH;
	car[3].dir = DIR_UP; car[3].speed = 25.0f;

	// DIR_LEFT
	car[4].x = CELL_X(2) - carW * 4; car[4].y = leftLaneY;
	car[4].dir = DIR_LEFT; car[4].speed = 20.0f;

	car[5].x = CELL_X(1) - carH; car[5].y = leftLaneY;
	car[5].dir = DIR_LEFT; car[5].speed = 25.0f;

	// DIR_RIGHT
	car[6].x = CELL_X(0); car[6].y = rightLaneY;
	car[6].dir = DIR_RIGHT; car[6].speed = 20.0f;

	car[7].x = CELL_X(2); car[7].y = rightLaneY;
	car[7].dir = DIR_RIGHT; car[7].speed = 25.0f;

	for (int i = 0; i < CARLIMIT; i++) {
		if (car[i].dir == DIR_UP || car[i].dir == DIR_DOWN) {
			car[i].width = cellSize / 6;
			car[i].height = carH;
		}
		else {
			car[i].width = carH;
			car[i].height = cellSize / 6;
		}
		car[i].color = RGB(rand() % 256, rand() % 256, rand() % 256);
		car[i].moving = MOVE;
	}
}

void InitStopLine() {
	vStopLine = CELL_Y(1) - CAR_STOPLINE_MARGIN_W;
	hStopLine = CELL_X(1) - CAR_STOPLINE_MARGIN_H;
}

void InitTrafficLight() {
	light.hState = RED;
	light.vState = GREEN;
	light.autoMode = FALSE;
}

void InitSignalPos() {
	vSignalPos.x = CELL_X(1) - SIGNAL_W - TRFLT_MARGIN_W;
	vSignalPos.y = CELL_Y(0) + TRFLT_MARGIN_H;

	hSignalPos.x = CELL_X(2) + TRFLT_MARGIN_W;
	hSignalPos.y = CELL_Y(2) + cellSize - SIGNAL_H - TRFLT_MARGIN_H;
}

void InitPerson() {
	person.x = CELL_X(1) - PERSON_W;
	person.y = CELL_Y(1) - PERSON_H;
	person.speed = 10.0f;
	person.crossing = STOP;
	person.diagMoving = STOP;
}

// 그리기
void DrawRoad(HDC mDC, int cellSize) {
	gridPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
	oldGridPen = (HPEN)SelectObject(mDC, gridPen);

	for (int y = 0; y < ROW; y++) {
		for (int x = 0; x < COL; x++) {
			if (x != 1 && y != 1)
				Rectangle(mDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);
			else {
				HBRUSH gridBrush = CreateSolidBrush(RGB(130, 130, 130));
				HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, gridBrush);

				HPEN Pen = CreatePen(PS_SOLID, 1, RGB(155, 155, 155));
				HPEN old = (HPEN)SelectObject(mDC, Pen);

				Rectangle(mDC, x * cellSize, y * cellSize, (x + 1) * cellSize, (y + 1) * cellSize);

				SelectObject(mDC, old);
				DeleteObject(Pen);

				SelectObject(mDC, oldBrush);
				DeleteObject(gridBrush);
			}
		}
	}

	SelectObject(mDC, oldGridPen);
	DeleteObject(gridPen);

	hPen = CreatePen(PS_SOLID, 5, RGB(247, 247, 99));
	oldPen = (HPEN)SelectObject(mDC, hPen);

	int centerX = cellSize + cellSize / 2;
	MoveToEx(mDC, centerX - 5, 0, NULL);
	LineTo(mDC, centerX - 5, cellSize - PERSON_H * 2);
	MoveToEx(mDC, centerX - 5, cellSize * 2 + PERSON_H * 2, NULL);
	LineTo(mDC, centerX - 5, cellSize * COL);

	MoveToEx(mDC, centerX + 5, 0, NULL);
	LineTo(mDC, centerX + 5, cellSize - PERSON_H * 2);
	MoveToEx(mDC, centerX + 5, cellSize * 2 + PERSON_H * 2, NULL);
	LineTo(mDC, centerX + 5, cellSize * COL);

	int centerY = cellSize + cellSize / 2;
	MoveToEx(mDC, 0, centerY - 5, NULL);
	LineTo(mDC, cellSize - PERSON_W * 2, centerY - 5);
	MoveToEx(mDC, cellSize * 2 + PERSON_W * 2, centerY - 5, NULL);
	LineTo(mDC, cellSize * ROW, centerY - 5);

	MoveToEx(mDC, 0, centerY + 5, NULL);
	LineTo(mDC, cellSize - PERSON_W * 2, centerY + 5);
	MoveToEx(mDC, cellSize * 2 + PERSON_W * 2, centerY + 5, NULL);
	LineTo(mDC, cellSize * ROW, centerY + 5);

	SelectObject(mDC, oldPen);
	DeleteObject(hPen);

	hPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
	oldPen = (HPEN)SelectObject(mDC, hPen);
	SelectObject(mDC, GetStockObject(WHITE_BRUSH));

	for (int i = 0; i < 6; i++) {
		Rectangle(mDC, CELL_X(1) - PERSON_W * 2, CELL_Y(1) + 5 + i * 40, CELL_X(1) - PERSON_W, CELL_Y(1) + PERSON_H - 13 + i * 40);
		Rectangle(mDC, CELL_X(1) - PERSON_W, CELL_Y(1) + 22 + i * 40, CELL_X(1), CELL_Y(1) + PERSON_H + 4 + i * 40);
	}

	for (int i = 0; i < 6; i++) {
		Rectangle(mDC, CELL_X(2), CELL_Y(1) + 5 + i * 40, CELL_X(2) + PERSON_W, CELL_Y(1) + PERSON_H - 13 + i * 40);
		Rectangle(mDC, CELL_X(2) + PERSON_W, CELL_Y(1) + 22 + i * 40, CELL_X(2) + PERSON_W * 2, CELL_Y(1) + PERSON_H + 4 + i * 40);
	}

	for (int i = 0; i < 6; i++) {
		Rectangle(mDC, CELL_X(1) + 2 + i * 40, CELL_Y(1) - PERSON_H * 2, CELL_X(1) + 2 + 16 + i * 40, CELL_Y(1) - PERSON_H);
		Rectangle(mDC, CELL_X(1) + 20 + i * 40, CELL_Y(1) - PERSON_H, CELL_X(1) + 36 + i * 40, CELL_Y(1));
	}

	for (int i = 0; i < 6; i++) {
		Rectangle(mDC, CELL_X(1) + 3 + i * 40, CELL_Y(2), CELL_X(1) + 5 + 16 + i * 40, CELL_Y(2) + PERSON_H);
		Rectangle(mDC, CELL_X(1) + 20 + i * 40, CELL_Y(2) + PERSON_H, CELL_X(1) + 36 + i * 40, CELL_Y(2) + PERSON_H * 2);
	}

	SelectObject(mDC, oldPen);
	DeleteObject(hPen);

	hPen = CreatePen(PS_SOLID, 3, RGB(255, 255, 255));
	oldPen = (HPEN)SelectObject(mDC, hPen);


	MoveToEx(mDC, 0, (CELL_CY(1) + CELL_Y(1)) / 2, NULL);
	LineTo(mDC, CELL_X(1) - PERSON_W * 2, (CELL_CY(1) + CELL_Y(1)) / 2);
	MoveToEx(mDC, CELL_X(2) + PERSON_W * 2, (CELL_CY(1) + CELL_Y(1)) / 2, NULL);
	LineTo(mDC, CELL_X(3), (CELL_CY(1) + CELL_Y(1)) / 2);

	MoveToEx(mDC, 0, (CELL_CY(1) + CELL_Y(2)) / 2, NULL);
	LineTo(mDC, CELL_X(1) - PERSON_W * 2, (CELL_CY(1) + CELL_Y(2)) / 2);
	MoveToEx(mDC, CELL_X(2) + PERSON_W * 2, (CELL_CY(1) + CELL_Y(2)) / 2, NULL);
	LineTo(mDC, CELL_X(3), (CELL_CY(1) + CELL_Y(2)) / 2);

	MoveToEx(mDC, (CELL_CX(1) + CELL_X(1)) / 2, 0, NULL);
	LineTo(mDC, (CELL_CX(1) + CELL_X(1)) / 2, CELL_Y(1) - PERSON_H * 2);
	MoveToEx(mDC, (CELL_CX(1) + CELL_X(1)) / 2, CELL_Y(2) + PERSON_H * 2, NULL);
	LineTo(mDC, (CELL_CX(1) + CELL_X(1)) / 2, CELL_Y(3));

	MoveToEx(mDC, (CELL_CX(1) + CELL_X(2)) / 2, 0, NULL);
	LineTo(mDC, (CELL_CX(1) + CELL_X(2)) / 2, CELL_Y(1) - PERSON_H * 2);
	MoveToEx(mDC, (CELL_CX(1) + CELL_X(2)) / 2, CELL_Y(2) + PERSON_H * 2, NULL);
	LineTo(mDC, (CELL_CX(1) + CELL_X(2)) / 2, CELL_Y(3));

	SelectObject(mDC, oldPen);
	DeleteObject(hPen);
}

void DrawOneCar(HDC mDC, int idx) {
	if (car[idx].x + car[idx].width > cellSize * COL) {
		int rightW = cellSize * COL - car[idx].x;
		int leftW = car[idx].width - rightW;
		Rectangle(mDC, car[idx].x, car[idx].y, cellSize * COL, car[idx].y + car[idx].height);
		Rectangle(mDC, 0, car[idx].y, leftW, car[idx].y + car[idx].height);
	}
	else if (car[idx].x < 0) {
		int rightW = car[idx].width + car[idx].x;
		int leftW = car[idx].width - rightW;
		Rectangle(mDC, cellSize * COL - leftW, car[idx].y, cellSize * COL, car[idx].y + car[idx].height);
		Rectangle(mDC, 0, car[idx].y, rightW, car[idx].y + car[idx].height);
	}
	else if (car[idx].y + car[idx].height > cellSize * ROW) {
		int bottomPart = cellSize * ROW - car[idx].y;
		int topPart = car[idx].height - bottomPart;
		Rectangle(mDC, car[idx].x, car[idx].y, car[idx].x + car[idx].width, cellSize * ROW);
		Rectangle(mDC, car[idx].x, 0, car[idx].x + car[idx].width, topPart);
	}
	else if (car[idx].y < 0) {
		int topPart = car[idx].height + car[idx].y;
		int bottomPart = car[idx].height - topPart;
		Rectangle(mDC, car[idx].x, cellSize * ROW - bottomPart, car[idx].x + car[idx].width, cellSize * ROW);
		Rectangle(mDC, car[idx].x, 0, car[idx].x + car[idx].width, topPart);
	}
	else
		Rectangle(mDC, car[idx].x, car[idx].y, car[idx].x + car[idx].width, car[idx].y + car[idx].height);
}

void DrawCars(HDC mDC) {
	for (int i = 0; i < CARLIMIT; i++) {
		SelectObject(mDC, GetStockObject(DC_BRUSH));
		SetDCBrushColor(mDC, car[i].color);
		DrawOneCar(mDC, i);
	}
}

void DrawSignalBox(HDC mDC, SignalPos pos, int state) {
	SelectObject(mDC, GetStockObject(DC_BRUSH));
	SetDCBrushColor(mDC, RGB(0, 0, 0));

	RoundRect(mDC, pos.x, pos.y, pos.x + SIGNAL_W, pos.y + SIGNAL_H, TRFLT_MARGIN_W + 5, TRFLT_MARGIN_H + 5);

	int cx[3] = { pos.x + SIGNAL_R * 2, pos.x + SIGNAL_R * 4, pos.x + SIGNAL_R * 6 };
	int cy = pos.y + SIGNAL_H / 2;

	COLORREF colors[3][2] = {
		{ RGB(80, 0, 0), RGB(255, 0, 0) }, { RGB(80, 80, 0), RGB(255, 255, 0) }, { RGB(0, 0, 80),RGB(0 ,0, 255) }
	};

	for (int i = 0; i < 3; i++) {
		int on = (state == i);

		SelectObject(mDC, GetStockObject(DC_BRUSH));
		SetDCBrushColor(mDC, colors[i][on]);

		Ellipse(mDC, cx[i] - SIGNAL_R, cy - SIGNAL_R, cx[i] + SIGNAL_R, cy + SIGNAL_R);
	}
}

void DrawTrafficLight(HDC mDC) {
	DrawSignalBox(mDC, vSignalPos, light.vState);
	DrawSignalBox(mDC, hSignalPos, light.hState);
}

void DrawPerson(HDC mDC) {
	SelectObject(mDC, GetStockObject(DC_BRUSH));
	SetDCBrushColor(mDC, RGB(251, 206, 177));

	Ellipse(mDC, person.x, person.y, person.x + PERSON_W - PERSON_MARGIN_W, person.y + PERSON_H - PERSON_MARGIN_H);
}

// 이동 로직
float GetDistToFront(int idx, int frontIdx) {
	float dist = 999999;
	int roadLen;

	switch (car[idx].dir) {
	case DIR_DOWN:
		roadLen = cellSize * ROW;
		dist = car[frontIdx].y - (car[idx].y + car[idx].height);
		if (dist < 0)
			dist += roadLen;
		break;
	case DIR_UP:
		roadLen = cellSize * ROW;
		dist = car[idx].y - (car[frontIdx].y + car[frontIdx].height);
		if (dist < 0)
			dist += roadLen;
		break;
	case DIR_RIGHT:
		roadLen = cellSize * COL;
		dist = car[frontIdx].x - (car[idx].x + car[idx].width);
		if (dist < 0)
			dist += roadLen;
		break;
	case DIR_LEFT:
		roadLen = cellSize * COL;
		dist = car[idx].x - (car[frontIdx].x + car[frontIdx].width);
		if (dist < 0)
			dist += roadLen;
		break;
	}

	return dist;
}

int FindFrontCar(int idx) {
	int frontIdx = -1;
	float minDist = 999999;

	for (int i = 0; i < CARLIMIT; i++) {

		if (i == idx) continue;
		if (car[idx].dir != car[i].dir) continue;

		float dist = GetDistToFront(idx, i);

		if (dist < minDist) {
			minDist = dist;
			frontIdx = i;
		}
	}

	return frontIdx;
}

int ShouldStop(int idx) {
	int frontIdx = FindFrontCar(idx);
	if (frontIdx != -1) {
		float dist = GetDistToFront(idx, frontIdx);
		if (dist <= GAP) {
			car[idx].waiting = WAITING;
			car[idx].waitStartTime = GetTickCount64();
			return 1;
		}
	}

	switch (car[idx].dir) {
	case DIR_DOWN:
		if ((light.vState == RED || light.vState == YELLOW) && car[idx].y + car[idx].height >= vStopLine && car[idx].y + car[idx].height <= vStopLine + GAP)
			return 1;
		break;
	case DIR_UP:
		if ((light.vState == RED || light.vState == YELLOW) && car[idx].y >= CELL_Y(2) && car[idx].y <= CELL_Y(2) + CAR_STOPLINE_MARGIN_H)
			return 1;
		break;
	case DIR_RIGHT:
		if ((light.hState == RED || light.hState == YELLOW) && car[idx].x + car[idx].width >= hStopLine && car[idx].x + car[idx].width <= hStopLine + GAP)
			return 1;
		break;
	case DIR_LEFT:
		if ((light.hState == RED || light.hState == YELLOW) && car[idx].x >= CELL_X(2) && car[idx].x <= CELL_X(2) + CAR_STOPLINE_MARGIN_W)
			return 1;
		break;
	}

	return 0;
}

int IsColliding(int carIdx) {
	float carLeft = car[carIdx].x;
	float carRight = car[carIdx].x + car[carIdx].width;
	float carTop = car[carIdx].y;
	float carBottom = car[carIdx].y + car[carIdx].height;

	float personLeft = person.x - PERSON_W;
	float personRight = person.x + PERSON_W * 2;
	float personTop = person.y - PERSON_H;
	float personBottom = person.y + PERSON_H * 2;

	return (carLeft < personRight && carRight > personLeft && carTop < personBottom && carBottom > personTop);
}

void MoveCars() {
	for (int i = 0; i < CARLIMIT; i++) {
		if (!car[i].moving) continue;

		if (IsColliding(i)) {
			car[i].colliding = 1;
			continue;
		}
		else
			car[i].colliding = 0;

		if (car[i].waiting) {
			if (GetTickCount64() - car[i].waitStartTime >= WAITINGTIME)
				car[i].waiting = END_WAITING;
			else
				continue;
		}

		if (ShouldStop(i)) continue;

		switch (car[i].dir) {
		case DIR_UP:
			car[i].y -= car[i].speed;
			if (car[i].y + car[i].height < 0)
				car[i].y = cellSize * ROW - car[i].height;
			break;
		case DIR_DOWN:
			car[i].y += car[i].speed;
			if (car[i].y > cellSize * ROW)
				car[i].y = 0;
			break;
		case DIR_LEFT:
			car[i].x -= car[i].speed;
			if (car[i].x + car[i].width < 0)
				car[i].x = cellSize * COL - car[i].width;
			break;
		case DIR_RIGHT:
			car[i].x += car[i].speed;
			if (car[i].x > cellSize * COL)
				car[i].x = 0;
			break;
		}
	}
}

void CarsStop(int gx, int gy) {
	light.vState = RED;
	light.hState = RED;
	person.diagMoving = MOVE;
}

int AllCarsStopped() {
	for (int i = 0; i < CARLIMIT; i++) {
		if (car[i].moving == MOVE && !car[i].colliding) {
			if (!ShouldStop(i)) return 0;
		}
	}

	return 1;
}

void RestartCars() {
	light.vState = GREEN;
	light.hState = RED;

	for (int i = 0; i < CARLIMIT; i++)
		car[i].moving = MOVE;
}

void MoveDiagonal() {
	if (!person.diagMoving) return;
	if (!AllCarsStopped()) return;

	switch (person.diagonal) {
	case DIR_DIAG_TOP_LEFT_CORNER:
		person.x += person.speed;
		person.y += person.speed;
		if (person.x > CELL_X(2) && person.y > CELL_Y(2)) {
			person.diagMoving = STOP;
			person.x = CELL_X(2) + PERSON_MARGIN_W;
			person.y = CELL_Y(2) + PERSON_MARGIN_H;

			if (person.waitForCars) {
				person.waitForCars = 0;
				RestartCars();
			}
		}
		break;
	case DIR_DIAG_TOP_RIGHT_CORNER:
		person.x -= person.speed;
		person.y += person.speed;
		if (person.x + PERSON_W < CELL_X(1) && person.y > CELL_Y(2)) {
			person.diagMoving = STOP;
			person.x = CELL_X(1) - PERSON_W;
			person.y = CELL_Y(2) + PERSON_MARGIN_H;

			if (person.waitForCars) {
				person.waitForCars = 0;
				RestartCars();
			}
		}
		break;
	case DIR_DIAG_BOTTOM_LEFT_CORNER:
		person.x += person.speed;
		person.y -= person.speed;
		if (person.x > CELL_X(2) && person.y + PERSON_H < CELL_Y(1)) {
			person.diagMoving = STOP;
			person.x = CELL_X(2) + PERSON_MARGIN_W;
			person.y = CELL_Y(1) - PERSON_H;

			if (person.waitForCars) {
				person.waitForCars = 0;
				RestartCars();
			}
		}
		break;
	case DIR_DIAG_BOTTOM_RIGHT_CORNER:
		person.x -= person.speed;
		person.y -= person.speed;
		if (person.x + PERSON_W < CELL_X(1) && person.y + PERSON_H < CELL_Y(1)) {
			person.diagMoving = STOP;
			person.x = CELL_X(1) - PERSON_W;
			person.y = CELL_Y(1) - PERSON_H;

			if (person.waitForCars) {
				person.waitForCars = 0;
				RestartCars();
			}
		}
		break;
	}
}

void MovePerson() {
	if (!person.crossing) return;

	switch (person.dir) {
	case DIR_UP:
		person.y -= person.speed;
		if (person.y + PERSON_H < CELL_Y(1)) {
			person.crossing = STOP;
			person.y = CELL_Y(1) - PERSON_H;
		}
		break;
	case DIR_DOWN:
		person.y += person.speed;
		if (person.y > CELL_Y(2)) {
			person.crossing = STOP;
			person.y = CELL_Y(2) + PERSON_MARGIN_H;
		}
		break;
	case DIR_LEFT:
		person.x -= person.speed;
		if (person.x + PERSON_W < CELL_X(1)) {
			person.crossing = STOP;
			person.x = CELL_X(1) - PERSON_W;
		}
		break;
	case DIR_RIGHT:
		person.x += person.speed;
		if (person.x > CELL_X(2)) {
			person.crossing = STOP;
			person.x = CELL_X(2) + PERSON_MARGIN_W;
		}
		break;
	}

	if (person.x == CELL_X(1) - PERSON_W && person.y == CELL_Y(1) - PERSON_H)
		person.diagonal = DIR_DIAG_TOP_LEFT_CORNER;
	else if (person.x == CELL_X(2) + PERSON_MARGIN_W && person.y == CELL_Y(1) - PERSON_H)
		person.diagonal = DIR_DIAG_TOP_RIGHT_CORNER;
	else if (person.x == CELL_X(1) - PERSON_W && person.y == CELL_Y(2) + PERSON_MARGIN_H)
		person.diagonal = DIR_DIAG_BOTTOM_LEFT_CORNER;
	else if (person.x == CELL_X(2) + PERSON_MARGIN_W && person.y == CELL_Y(2) + PERSON_MARGIN_H)
		person.diagonal = DIR_DIAG_BOTTOM_RIGHT_CORNER;
}

void StartCrossing() {
	if (person.crossing == MOVE) return;

	if (light.vState == RED && person.x < CELL_X(1)) {
		person.crossing = MOVE;
		person.dir = DIR_RIGHT;
	}
	else if (light.hState == RED && person.y < CELL_Y(1)) {
		person.crossing = MOVE;
		person.dir = DIR_DOWN;
	}
	else if (light.vState == RED && person.x > CELL_X(2)) {
		person.crossing = MOVE;
		person.dir = DIR_LEFT;
	}
	else if (light.hState == RED && person.y > CELL_Y(2)) {
		person.crossing = MOVE;
		person.dir = DIR_UP;
	}
}

// 신호등
int ChangeSignal(int mx, int my) {
	int vCx[3] = { vSignalPos.x + SIGNAL_R * 2, vSignalPos.x + SIGNAL_R * 4 , vSignalPos.x + SIGNAL_R * 6 };
	int vCy = vSignalPos.y + SIGNAL_H / 2;

	int hCx[3] = { hSignalPos.x + SIGNAL_R * 2, hSignalPos.x + SIGNAL_R * 4 , hSignalPos.x + SIGNAL_R * 6 };
	int hCy = hSignalPos.y + SIGNAL_H / 2;

	for (int i = 0; i < 3; i++) {
		int dx = mx - vCx[i];
		int dy = my - vCy;
		if (dx * dx + dy * dy <= SIGNAL_R * SIGNAL_R) {
			if (i == 0) {
				light.vState = RED;
				light.hState = GREEN;
				StartCrossing();
			}
			else if (i == 1) {
				if (light.vState == RED) {
					light.vState = YELLOW;
					light.hState = YELLOW;
					light.yellowStartTime = GetTickCount64();
					light.yellowTarget = GREEN;
					StartCrossing();
				}
				else if (light.vState == GREEN) {
					light.vState = YELLOW;
					light.hState = YELLOW;
					light.yellowStartTime = GetTickCount64();
					light.yellowTarget = RED;
					StartCrossing();
				}
			}
			else if (i == 2) {
				light.vState = GREEN;
				light.hState = RED;
				StartCrossing();
			}
			return CLICK;
		}

		dx = mx - hCx[i];
		dy = my - hCy;
		if (dx * dx + dy * dy <= SIGNAL_R * SIGNAL_R) {
			if (i == 0) {
				light.hState = RED;
				light.vState = GREEN;
				StartCrossing();
			}
			else if (i == 1) {
				if (light.hState == RED) {
					light.hState = YELLOW;
					light.vState = YELLOW;
					light.yellowStartTime = GetTickCount64();
					light.yellowTarget = GREEN;
					StartCrossing();
				}
				else if (light.hState == GREEN) {
					light.hState = YELLOW;
					light.vState = YELLOW;
					light.yellowStartTime = GetTickCount64();
					light.yellowTarget = RED;
					StartCrossing();
				}
			}
			else if (i == 2) {
				light.hState = GREEN;;
				light.vState = RED;
				StartCrossing();
			}
			return CLICK;
		}
	}

	return NOT_CLICK;
}

void AutoSignalStep() {
	if (light.vState == RED) {
		light.vState = YELLOW;
		light.hState = YELLOW;
		light.yellowStartTime = GetTickCount64();
		light.yellowTarget = GREEN;
	}
	else if (light.vState == GREEN) {
		light.vState = YELLOW;
		light.hState = YELLOW;
		light.yellowStartTime = GetTickCount64();
		light.yellowTarget = RED;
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

	RECT rect = { 0,0,768,768 };

	WndClass.cbSize = sizeof(WndClass);
	WndClass.style = CS_HREDRAW | CS_VREDRAW;
	WndClass.lpfnWndProc = (WNDPROC)WndProc;
	WndClass.cbClsExtra = 0;
	WndClass.cbWndExtra = 0;
	WndClass.hInstance = hInstance;
	WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	WndClass.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
	WndClass.lpszMenuName = NULL;
	WndClass.lpszClassName = lpszClass;
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	RegisterClassEx(&WndClass);
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, rect.right - rect.left, rect.bottom - rect.top, NULL, LoadMenu(g_hInst, MAKEINTRESOURCE(IDR_MENU1)), hInstance, NULL);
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

	static int mx, my, gx, gy;

	switch (uMsg) {
	case WM_CREATE:
		srand((unsigned int)time(NULL));

		InitTrafficLight();
		InitStopLine();
		InitPerson();
		SetTimer(hWnd, TIMER_MOVE, CAR_MOVE_TIME, NULL);
		SetTimer(hWnd, TIMER_SIGNAL, SIGNAL_TIME, NULL);

		break;
	case WM_SIZE:
		InitSignalPos();
		InitCars();
		InitPerson();

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_TIMER:
		if (wParam == TIMER_MOVE) {
			MoveCars();
			MovePerson();
			MoveDiagonal();

			if (light.vState == YELLOW) {
				if (GetTickCount64() - light.yellowStartTime >= WAITINGSIGNAL) {
					light.vState = light.yellowTarget;
					light.hState = (light.yellowTarget == GREEN) ? RED : GREEN;
					StartCrossing();
				}
			}
			if (light.hState == YELLOW) {
				if (GetTickCount64() - light.yellowStartTime >= WAITINGSIGNAL) {
					light.hState = light.yellowTarget;
					light.vState = (light.yellowTarget == GREEN) ? RED : GREEN;
					StartCrossing();
				}
			}
		}
		if (wParam == TIMER_SIGNAL) {
			if (light.autoMode) {
				AutoSignalStep();
			}

			if (light.vState == YELLOW) {
				if (GetTickCount64() - light.yellowStartTime >= WAITINGSIGNAL) {
					light.vState = light.yellowTarget;
					light.hState = (light.yellowTarget == GREEN) ? RED : GREEN;
				}
			}
			if (light.hState == YELLOW) {
				if (GetTickCount64() - light.yellowStartTime >= WAITINGSIGNAL) {
					light.hState = light.yellowTarget;
					light.vState = (light.yellowTarget == GREEN) ? RED : GREEN;
				}
			}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_LBUTTONDOWN:
		mx = LOWORD(lParam);
		my = HIWORD(lParam);

		if (!ChangeSignal(mx, my)) {
			gx = mx / cellSize;
			gy = my / cellSize;

			CarsStop(gx, gy);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_RBUTTONDOWN:
		if (person.diagMoving == MOVE) {
			person.waitForCars = 1;
		}
		else
			RestartCars();

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_CHAR:
		if (wParam == '-') {
			for (int i = 0; i < CARLIMIT; i++) {
				if (car[i].speed < 5.0f)
					break;
				car[i].speed -= 0.25f;
			}
		}
		else if (wParam == '=') {
			for (int i = 0; i < CARLIMIT; i++) {
				if (car[i].speed > 50.0f)
					break;
				car[i].speed += 0.25f;
			}
		}
		else if (wParam == 'a' || wParam == 'A')
			light.autoMode = !light.autoMode;
		else if (wParam == 'q' || wParam == 'Q')
			DestroyWindow(hWnd);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case ID_HV_H:
			light.hState = GREEN;
			light.vState = RED;
			break;
		case ID_HV_H40002:
			light.hState = RED;
			light.vState = GREEN;
			break;
		case ID_AUTO:
			light.autoMode = !light.autoMode;
			break;
		case ID_STOP:
			light.autoMode = FALSE;
			break;
		case ID_QUIT:
			DestroyWindow(hWnd);
			break;
		}
		break;
	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		oldBitMap = (HBITMAP)SelectObject(mDC, hBitmap);
		FillRect(mDC, &rt, (HBRUSH)GetStockObject(LTGRAY_BRUSH));

		DrawRoad(mDC, cellSize);
		DrawPerson(mDC);
		DrawCars(mDC);
		DrawTrafficLight(mDC);

		BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldBitMap);
		DeleteObject(hBitmap);
		DeleteDC(mDC);

		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		KillTimer(hWnd, TIMER_MOVE);
		KillTimer(hWnd, TIMER_SIGNAL);
		PostQuitMessage(0);
		break;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}