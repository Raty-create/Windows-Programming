#include <Windows.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#pragma comment(lib, "msimg32.lib")

#define PACMAN_LIMIT 4
#define PREY_LIMIT 20
#define OBSTACLE_LIMIT 10
#define BULLET_LIMIT 50
#define PATH_HISTORY_LIMIT 300

#define TIMER_PACMAN 1
#define TIMER_SPECIAL_ANIM 2
#define PACMAN_FRAME 64
#define SPECIAL_TIMER_INTERVAL 1500

typedef enum { PACMAN_DIR_RIGHT, PACMAN_DIR_LEFT, PACMAN_DIR_UP, PACMAN_DIR_DOWN } PACMAM_DIRECTION;

typedef struct {
    float x, y;
    int dirX, dirY;
    float speed;
    int frame;
    int size;
    COLORREF color;
    int dirRow;
    BOOL isJumping;
    float jumpVec;
    float z;
    BOOL isSpecialAnim;
} PACMAN;

typedef struct {
    RECT rect;
    COLORREF color;
    BOOL isActive;
    int hp;
} OBSTACLE;

typedef struct {
    float x, y;
    int dirX, dirY;
    float speed;
    int size;
    COLORREF color;
    BOOL isActive;
} PREY;

typedef struct {
    float x, y;
    int dirX, dirY;
    float speed;
    int size;
    COLORREF color;
    BOOL isActive;
} BULLET;

typedef struct { float x, y; } POSITION;

// 윈도우 크기
int Wnd_W, Wnd_H;

// 팩맨 전역변수
PACMAN g_pacman[PACMAN_LIMIT];
int g_activePacmanCnt = 1;
int g_pacmanSpecialFrame = 0;

// 본체 팩맨의 위치 기록을 담을 배열과 현재 기록 카운터
POSITION g_pacmanPath[PATH_HISTORY_LIMIT];
int g_pathCnt = 0;

// 장애물 전역변수
OBSTACLE g_obstacles[OBSTACLE_LIMIT];

// 먹이 전역변수
PREY g_prey[PREY_LIMIT];
int g_spawnedPreyCnt;
int g_spawnTimer;

// 총알 전역변수
BULLET g_bullet[BULLET_LIMIT];

// 배경 이미지 관련 BMP 변수
HBITMAP g_hBgBmp;
int g_bgW, g_bgH;

// 팩맨 관련 BMP 변수
HBITMAP g_hPmBmp;
int g_pmW, g_pmH;

HBITMAP g_hPmClickBmp;
int g_pmClickW, g_pmClickH;

// 전방선언
void LoadBgImage();
void LoadPacManImage();
void LoadClickPacManImage();

BOOL IsPositionInvalid(RECT targetRect);
void InitPacMan();
void InitObstacle();
void InitPrey();

void UpdateGame(HWND hWnd);
void UpdatePacManJump();
void MovePacMan();
void MovePrey();
void MoveTwinPacMan();
void SpawnPrey();
void ShootBullet();
void JumpPacMan();
void CopyPastePacMan();
void ExplodePreyAndRecreate();

void HandleObstacleCollision();
void HandlePreyCollision();
void HandleBulletObstacleCollision();
void HandleBulletPreyCollision();

void DrawGame(HWND hWnd, HDC hDC);
void DrawPacManAnim(HDC hDC, PACMAN* g_pacman);
void DrawPacManClickAnim(HDC hDC);
void DrawObstacle(HDC hDC);
void DrawPrey(HDC hDC);
void DrawBullet(HDC hDC);

void HandleLButtonDown(HWND hWnd, int x, int y);
void HandleRButtonDown(HWND hWnd, int x, int y);

void OnTimer(HWND hWnd, UINT_PTR id);

void HandleKey(HWND hWnd, int key);

// 이미지 로드
void LoadBgImage() {
    g_hBgBmp = (HBITMAP)LoadImage(NULL, L"pacman_bg_image.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBgBmp) {
        BITMAP bgBmp;
        GetObject(g_hBgBmp, sizeof(BITMAP), &bgBmp);

        g_bgW = bgBmp.bmWidth;
        g_bgH = bgBmp.bmHeight;
    }
}

void LoadPacManImage() {
    g_hPmBmp = (HBITMAP)LoadImage(NULL, L"pacman.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hPmBmp) {
        BITMAP pmBmp;
        GetObject(g_hPmBmp, sizeof(BITMAP), &pmBmp);

        g_pmW = pmBmp.bmWidth / 2;
        g_pmH = pmBmp.bmHeight / 4;
    }
}

void LoadClickPacManImage() {
    g_hPmClickBmp = (HBITMAP)LoadImage(NULL, L"pacman_click.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hPmClickBmp) {
        BITMAP pmCBmp;
        GetObject(g_hPmClickBmp, sizeof(BITMAP), &pmCBmp);

        g_pmClickW = pmCBmp.bmWidth / 7;
        g_pmClickH = pmCBmp.bmHeight;
    }
}

// 지정한 사각형이 장애물이나 팩맨 안전구역과 겹치는지 체크하는 함수
BOOL IsPositionInvalid(RECT targetRect) {
    int safeCenterX = Wnd_W / 2;
    int safeCenterY = Wnd_H / 2;
    int safeRadius = 150;

    RECT safeRect = { safeCenterX - safeRadius, safeCenterY - safeRadius, safeCenterX + safeRadius, safeCenterY + safeRadius };
    RECT dummy;

    if (IntersectRect(&dummy, &targetRect, &safeRect)) return TRUE;

    for (int j = 0; j < OBSTACLE_LIMIT; j++) {
        if (IntersectRect(&dummy, &targetRect, &g_obstacles[j].rect)) return TRUE;
    }

    return FALSE;
}

// 초기화
void InitPacMan() {
    g_pacman[0].x = (float)Wnd_W / 2;
    g_pacman[0].y = (float)Wnd_H / 2;
    g_pacman[0].speed = 15.0f;
    g_pacman[0].frame = 0;
    g_pacman[0].size = 60;
    g_pacman[0].color = RGB(255, 255, 0);
    g_pacman[0].dirRow = PACMAN_DIR_RIGHT;
    g_pacman[0].isJumping = FALSE;
    g_pacman[0].isSpecialAnim = FALSE;
}

void InitObstacle() {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        while (TRUE) {
            int wallW = rand() % 101 + 50;
            int wallH = rand() % 101 + 50;

            int left = rand() % (Wnd_W - wallW);
            int top = rand() % (Wnd_H - wallH);
            int right = left + wallW;
            int bottom = top + wallH;

            RECT targetRect = { left, top, right, bottom };

            if (IsPositionInvalid(targetRect)) continue;

            SetRect(&g_obstacles[i].rect, left, top, right, bottom);
            g_obstacles[i].color = RGB(0, 80, 239);
            g_obstacles[i].isActive = TRUE;

            g_obstacles[i].hp = (wallW * wallH) / 100;
            break;
        }
    }
}

void InitPrey() {
    g_spawnedPreyCnt = 0;
    g_spawnTimer = 0;

    for (int i = 0; i < PREY_LIMIT; i++) {
        g_prey[i].size = 20;

        while (TRUE) {
            int left = rand() % (Wnd_W - g_prey[i].size);
            int top = rand() % (Wnd_H - g_prey[i].size);
            int right = left + g_prey[i].size;
            int bottom = top + g_prey[i].size;

            RECT targetRect = { left, top, right, bottom };

            if (IsPositionInvalid(targetRect)) continue;

            g_prey[i].x = (float)(left + right) / 2.0f;
            g_prey[i].y = (float)(top + bottom) / 2.0f;
            g_prey[i].speed = (float)(rand() % 21 + 5);
            g_prey[i].color = RGB(rand() % 156 + 100, rand() % 156 + 100, rand() % 156 + 100);
            g_prey[i].isActive = FALSE;

            int randDir = rand() % 4;
            switch (randDir) {
            case 0: g_prey[i].dirX = 1; g_prey[i].dirY = 0; break;
            case 1: g_prey[i].dirX = -1; g_prey[i].dirY = 0; break;
            case 2: g_prey[i].dirX = 0; g_prey[i].dirY = -1; break;
            case 3: g_prey[i].dirX = 0; g_prey[i].dirY = 1; break;
            }
            break;
        }
    }
}

void InitBullet() {
    for (int i = 0; i < BULLET_LIMIT; i++) {
        g_bullet[i].isActive = FALSE;
        g_bullet[i].size = 20;
        g_bullet[i].speed = 30.0f;
        g_bullet[i].color = RGB(255, 255, 255);
    }
}

// 게임 로직 업데이트
void UpdateGame(HWND hWnd, PACMAN* g_pacman) {
    g_pacman->frame = (g_pacman->frame + 1) % 2;
    if (g_pacman->isSpecialAnim) g_pacmanSpecialFrame = (g_pacmanSpecialFrame + 1) % 7;
}

void UpdatePacManJump() {
    for (int i = 0; i < g_activePacmanCnt; i++) {
        if (!g_pacman[i].isJumping) return;

        g_pacman[i].z += g_pacman[i].jumpVec;
        g_pacman[i].jumpVec -= 1.5f;

        if (g_pacman[i].z <= 0.0f) {
            g_pacman[i].z = 0.0f;
            g_pacman[i].isJumping = FALSE;
        }
    }
}

// 게임 로직
void MovePacMan() {
    HandleObstacleCollision();
    HandlePreyCollision();
    MoveTwinPacMan();
}

void SpawnPrey() {
    if (g_spawnedPreyCnt < PREY_LIMIT) {
        g_spawnTimer++;

        if (g_spawnTimer >= 32) {
            g_spawnTimer = 0;

            g_prey[g_spawnedPreyCnt].isActive = TRUE;
            g_spawnedPreyCnt++;
        }
    }
}

void MovePrey() {
    for (int i = 0; i < PREY_LIMIT; i++) {
        if (!g_prey[i].isActive) continue;

        int halfSize = g_prey[i].size / 2;

        // x축 이동 및 충돌 체크
        g_prey[i].x += g_prey[i].dirX * g_prey[i].speed;

        RECT preyRectX;
        SetRect(&preyRectX, (int)g_prey[i].x - halfSize, (int)g_prey[i].y - halfSize, (int)g_prey[i].x + halfSize, (int)g_prey[i].y + halfSize);

        BOOL isCollideX = FALSE;
        for (int j = 0; j < OBSTACLE_LIMIT; j++) {
            if (!g_obstacles[j].isActive) continue;

            RECT dummy;
            if (IntersectRect(&dummy, &preyRectX, &g_obstacles[j].rect)) { isCollideX = TRUE; break; }
        }
        // 장애물 충돌 처리
        if (isCollideX) {
            g_prey[i].x -= g_prey[i].dirX * g_prey[i].speed;
            g_prey[i].dirX = -g_prey[i].dirX;
        }
        // 화면 왼쪽 벽 탈출 판정
        else if (preyRectX.left <= 0) {
            g_prey[i].x = (float)halfSize;
            g_prey[i].dirX = -g_prey[i].dirX;
        }
        // 화면 오른쪽 벽 탈출 판정
        else if (preyRectX.right >= Wnd_W) {
            g_prey[i].x = (float)(Wnd_W - halfSize);
            g_prey[i].dirX = -g_prey[i].dirX;
        }

        // y축 이동 및 충돌 체크
        g_prey[i].y += g_prey[i].dirY * g_prey[i].speed;

        RECT preyRectY;
        SetRect(&preyRectY, (int)g_prey[i].x - halfSize, (int)g_prey[i].y - halfSize, (int)g_prey[i].x + halfSize, (int)g_prey[i].y + halfSize);

        BOOL isCollideY = FALSE;
        for (int j = 0; j < OBSTACLE_LIMIT; j++) {
            if (!g_obstacles[j].isActive) continue;

            RECT dummy;
            if (IntersectRect(&dummy, &preyRectY, &g_obstacles[j].rect)) { isCollideY = TRUE; break; }
        }
        // 장애물 충돌 처리
        if (isCollideY) {
            g_prey[i].y -= g_prey[i].dirY * g_prey[i].speed;
            g_prey[i].dirY = -g_prey[i].dirY;
        }
        // 화면 위쪽 벽 탈출 판정
        else if (preyRectY.top <= 0) {
            g_prey[i].y = (float)halfSize;
            g_prey[i].dirY = -g_prey[i].dirY;
        }
        // 화면 아래쪽 벽 탈출 판정
        else if (preyRectY.bottom >= Wnd_H) {
            g_prey[i].y = (float)(Wnd_H - halfSize);
            g_prey[i].dirY = -g_prey[i].dirY;
        }
    }
}

void MoveBullet() {
    for (int i = 0; i < BULLET_LIMIT; i++) {
        if (!g_bullet[i].isActive) continue;

        g_bullet[i].x += g_bullet[i].dirX * g_bullet[i].speed;
        g_bullet[i].y += g_bullet[i].dirY * g_bullet[i].speed;

        if (g_bullet[i].x < 0 || g_bullet[i].x > Wnd_W || g_bullet[i].y < 0 || g_bullet[i].y > Wnd_H) g_bullet[i].isActive = FALSE;
    }
}

void MoveTwinPacMan() {
    if (g_pathCnt >= PATH_HISTORY_LIMIT) {
        for (int i = 1; i < PATH_HISTORY_LIMIT; i++)
            g_pacmanPath[i - 1] = g_pacmanPath[i];
        g_pacmanPath[PATH_HISTORY_LIMIT - 1].x = g_pacman[0].x;
        g_pacmanPath[PATH_HISTORY_LIMIT - 1].y = g_pacman[0].y;
    }
    else {
        g_pacmanPath[g_pathCnt].x = g_pacman[0].x;
        g_pacmanPath[g_pathCnt].y = g_pacman[0].y;
        g_pathCnt++;
    }

    int frameDelay = 12;

    for (int i = 1; i < g_activePacmanCnt; i++) {
        int targetIdx = g_pathCnt - 1 - (i * frameDelay);

        if (targetIdx < 0) {
            g_pacman[i].x = g_pacman[i - 1].x;
            g_pacman[i].y = g_pacman[i - 1].y;
            continue;
        }

        float dx = g_pacmanPath[targetIdx].x - g_pacman[i].x;
        float dy = g_pacmanPath[targetIdx].y - g_pacman[i].y;

        g_pacman[i].x = g_pacmanPath[targetIdx].x;
        g_pacman[i].y = g_pacmanPath[targetIdx].y;

        if (fabs(dx) > 0.1f || fabs(dy) > 0.1f) {
            if (fabs(dx) > fabs(dy)) g_pacman[i].dirRow = (dx > 0) ? PACMAN_DIR_RIGHT : PACMAN_DIR_LEFT;
            else g_pacman[i].dirRow = (dy > 0) ? PACMAN_DIR_DOWN : PACMAN_DIR_UP;
        }
    }
}

void JumpPacMan() {
    for (int i = 0; i < g_activePacmanCnt; i++) {
        g_pacman[i].isJumping = TRUE;
        g_pacman[i].jumpVec = 15.0f;
        g_pacman[i].z = 0.0f;
    }
}

void CopyPastePacMan() {
    if (g_activePacmanCnt < PACMAN_LIMIT) {
        g_pacman[g_activePacmanCnt] = g_pacman[g_activePacmanCnt - 1];
        g_pacman[g_activePacmanCnt].dirX = 0;
        g_pacman[g_activePacmanCnt].dirY = 0;
        g_activePacmanCnt++;
    }
}
void ExplodePreyAndRecreate() {
    for (int i = 0; i < g_spawnedPreyCnt; i++)
        g_prey[i].isActive = FALSE;
    InitPrey();
}

// 충돌 체크 및 처리
void HandleObstacleCollision() {
    for (int i = 0; i < g_activePacmanCnt; i++) {
        int half = g_pacman[i].size / 2;

        // x축 이동 및 충돌 체크
        g_pacman[i].x += g_pacman[i].speed * g_pacman[i].dirX;

        RECT PmRectX;
        SetRect(&PmRectX, (int)g_pacman[i].x - half, (int)g_pacman[i].y - half, (int)g_pacman[i].x + half, (int)g_pacman[i].y + half);

        for (int j = 0; j < OBSTACLE_LIMIT; j++) {
            if (!g_obstacles[j].isActive) continue;

            RECT dummy;
            if (IntersectRect(&dummy, &PmRectX, &g_obstacles[j].rect) || PmRectX.left <= 0 || PmRectX.right >= Wnd_W) {
                /*g_pacman[i].dirRow = (g_pacman[i].dirX == 1) ? PACMAN_DIR_LEFT : PACMAN_DIR_RIGHT;
                g_pacman[i].dirX = -g_pacman[i].dirX;*/
                g_pacman[i].x -= g_pacman[i].speed * g_pacman[i].dirX;
                break;
            }
        }
        // y축 이동 및 충돌 체크
        g_pacman[i].y += g_pacman[i].speed * g_pacman[i].dirY;

        RECT PmRectY;
        SetRect(&PmRectY, (int)g_pacman[i].x - half, (int)g_pacman[i].y - half, (int)g_pacman[i].x + half, (int)g_pacman[i].y + half);

        for (int j = 0; j < OBSTACLE_LIMIT; j++) {
            if (!g_obstacles[j].isActive) continue;

            RECT dummy;
            if (IntersectRect(&dummy, &PmRectY, &g_obstacles[j].rect) || PmRectY.top <= 0 || PmRectY.bottom >= Wnd_H) {
                /*g_pacman[i].dirRow = (g_pacman[i].dirY == 1) ? PACMAN_DIR_UP : PACMAN_DIR_DOWN;
                g_pacman[i].dirY = -g_pacman[i].dirY;*/
                g_pacman[i].y -= g_pacman[i].speed * g_pacman[i].dirY;
                break;
            }
        }
    }
}

void HandlePreyCollision() {
    for (int i = 0; i < PREY_LIMIT; i++) {
        if (!g_prey[i].isActive) continue;

        float dx = g_pacman[0].x - g_prey[i].x;
        float dy = g_pacman[0].y - g_prey[i].y;

        float dist = dx * dx + dy * dy;

        float radiusSum = (float)(g_pacman[0].size / 2 + g_prey[i].size / 2);
        float radiusSumSq = radiusSum * radiusSum;

        if (dist < radiusSumSq) {
            g_prey[i].isActive = FALSE;

            for (int j = 0; j < g_activePacmanCnt; j++) {
                g_pacman[j].size += 10;

                g_pacman[j].color = g_prey[i].color;
            }
        }
    }
}

void HandleBulletObstacleCollision() {
    for (int i = 0; i < BULLET_LIMIT; i++) {
        if (!g_bullet[i].isActive) continue;

        int bHalf = g_bullet[i].size / 2;
        RECT bRect = { (int)g_bullet[i].x - bHalf, (int)g_bullet[i].y - bHalf, (int)g_bullet[i].x + bHalf, (int)g_bullet[i].y + bHalf };
        
        RECT dummy;
        for (int j = 0; j < OBSTACLE_LIMIT; j++) {
            if (!g_obstacles[j].isActive) continue;

            if (IntersectRect(&dummy, &bRect, &g_obstacles[j].rect)) {
                g_bullet[i].isActive = FALSE;

                g_obstacles[j].hp -= 30;
                g_bullet[i].speed += 2.0f;
                for (int k = 0; k < g_activePacmanCnt; k++)
                    g_pacman[k].speed += 1.0f;

                if (g_obstacles[j].hp <= 0) g_obstacles[j].isActive = FALSE;
                break;
            }
        }
    }
}

void HandleBulletPreyCollision() {
    for (int i = 0; i < BULLET_LIMIT; i++) {
        if (!g_bullet[i].isActive) continue;

        for (int j = 0; j < PREY_LIMIT; j++) {
            float dx = g_bullet[i].x - g_prey[j].x;
            float dy = g_bullet[i].y - g_prey[j].y;

            float dist = dx * dx + dy * dy;

            float radiusSum = (float)(g_bullet[i].size / 2 + g_prey[j].size / 2);
            float radiusSumSq = radiusSum * radiusSum;

            if (dist < radiusSumSq) {
                g_bullet[i].isActive = FALSE;

                int tempDirX = g_prey[j].dirX;
                g_prey[j].dirX = -g_prey[j].dirY;
                g_prey[j].dirY = tempDirX;

                for (int k = 0; k < PREY_LIMIT; k++) {
                    if (!g_prey[k].isActive) {
                        g_prey[k].isActive = TRUE;
                        g_prey[k].x = g_prey[j].x;
                        g_prey[k].y = g_prey[j].y;
                        g_prey[k].speed = g_prey[j].speed;
                        g_prey[k].size = g_prey[j].size;
                        g_prey[k].color = RGB(rand() % 256, rand() % 256, rand() % 256);
                        g_prey[k].dirX = -g_prey[j].dirX;
                        g_prey[k].dirY = -g_prey[j].dirY;
                        break;
                    }
                }
                break;
            }
        }
    }
}

void ShootBullet() {
    if (!(g_pacman[0].dirX == 0 && g_pacman[0].dirY == 0)) {
        if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
            for (int i = 0; i < BULLET_LIMIT; i++) {
                if (!g_bullet[i].isActive) {
                    g_bullet[i].isActive = TRUE;

                    g_bullet[i].dirX = g_pacman[0].dirX;
                    g_bullet[i].dirY = g_pacman[0].dirY;
                    g_bullet[i].x = g_pacman[0].x;
                    g_bullet[i].y = g_pacman[0].y;

                    break;
                }
            }
        }
    }
}

// 화면 렌더링 함수 (더블 버퍼링 적용)
void DrawGame(HWND hWnd, HDC hDC) {
    RECT rect;
    GetClientRect(hWnd, &rect);

    HDC hMemDC = CreateCompatibleDC(hDC);
    HBITMAP hMemBitmap = CreateCompatibleBitmap(hDC, rect.right, rect.bottom);
    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hMemBitmap);

    // 배경 이미지 그리기
    if (g_hBgBmp) {
        HDC hBgDC = CreateCompatibleDC(hMemDC);
        HBITMAP hOldBgBmp = (HBITMAP)SelectObject(hBgDC, g_hBgBmp);

        StretchBlt(hMemDC, 0, 0, rect.right, rect.bottom, hBgDC, 0, 0, g_bgW, g_bgH, SRCCOPY);

        SelectObject(hBgDC, hOldBgBmp);
        DeleteDC(hBgDC);
    }

    // 장애물 그리기
    DrawObstacle(hMemDC);

    // 먹이 그리기
    DrawPrey(hMemDC);
    
    // 총알 그리기
    DrawBullet(hMemDC);

    // 팩맨 그리기
    for (int i = 0; i < g_activePacmanCnt; i++) {
        if (g_pacman[0].isSpecialAnim) DrawPacManClickAnim(hMemDC);
        else DrawPacManAnim(hMemDC, &g_pacman[i]);
    }

    BitBlt(hDC, 0, 0, rect.right, rect.bottom, hMemDC, 0, 0, SRCCOPY);

    SelectObject(hMemDC, hOldBitmap);
    DeleteDC(hMemDC);
    DeleteObject(hMemBitmap);
}

void DrawPacManAnim(HDC hDC, PACMAN* g_pacman) {
    if (g_hPmBmp) {
        int srcX = (int)g_pacman->frame * g_pmW;
        int srcY = g_pacman->dirRow * g_pmH;

        int curSize = g_pacman->size;

        int destX = (int)g_pacman->x - (curSize / 2);
        int destY = (int)g_pacman->y - (curSize / 2) - (int)g_pacman->z;

        /*int destX = (int)g_pacman->x - (curSize / 2);
        int destY = (int)g_pacman->y - (curSize / 2);

        if (g_pacman->dirX != 0) {
            destY -= (int)g_pacman->z;
        }
        else if (g_pacman->dirY != 0) {
            destX -= (int)g_pacman->z;
        }*/
        

        HPEN hPen = CreatePen(PS_SOLID, 1, g_pacman->color);
        HPEN hOldPen = (HPEN)SelectObject(hDC, hPen);

        HBRUSH hBrush = CreateSolidBrush(g_pacman->color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hDC, GetStockObject(NULL_BRUSH));

        Ellipse(hDC, destX - 3, destY - 3, destX + curSize + 3, destY + curSize + 3);

        SelectObject(hDC, hOldPen);
        DeleteObject(hPen);
        SelectObject(hDC, hOldBrush);
        DeleteObject(hBrush);

        HDC hPmDC = CreateCompatibleDC(hDC);
        HBITMAP hOldPmBmp = (HBITMAP)SelectObject(hPmDC, g_hPmBmp);

        TransparentBlt(hDC, destX, destY, curSize, curSize, hPmDC, srcX, srcY, g_pmW, g_pmH, RGB(0, 0, 0));

        SelectObject(hPmDC, hOldPmBmp);
        DeleteDC(hPmDC);
    }
}

void DrawPacManClickAnim(HDC hDC) {
    if (g_hPmClickBmp) {
        int srcX = g_pacmanSpecialFrame * g_pmClickW;
        int srcY = 0;

        int curSize = g_pacman[0].size;

        int destX = (int)g_pacman[0].x - (curSize / 2);
        int destY = (int)g_pacman[0].y - (curSize / 2) - (int)g_pacman[0].z;

        HDC hPmClickDC = CreateCompatibleDC(hDC);
        HBITMAP hOldPmClickBmp = (HBITMAP)SelectObject(hPmClickDC, g_hPmClickBmp);

        TransparentBlt(hDC, destX, destY, curSize, curSize, hPmClickDC, srcX, srcY, g_pmClickW, g_pmClickH, RGB(255, 255, 255));

        SelectObject(hPmClickDC, hOldPmClickBmp);
        DeleteDC(hPmClickDC);
    }
}

void DrawObstacle(HDC hDC) {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        if (!g_obstacles[i].isActive) continue;

        HPEN hPen = CreatePen(PS_SOLID, 1, g_obstacles[i].color);
        HPEN hOldPen = (HPEN)SelectObject(hDC, hPen);

        HBRUSH hBrush = CreateSolidBrush(g_obstacles[i].color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hDC, hBrush);

        RoundRect(hDC, g_obstacles[i].rect.left, g_obstacles[i].rect.top, g_obstacles[i].rect.right, g_obstacles[i].rect.bottom, 20, 20);

        SelectObject(hDC, hOldPen);
        DeleteObject(hPen);
        SelectObject(hDC, hOldBrush);
        DeleteObject(hBrush);
    }
}

void DrawPrey(HDC hDC) {
    for (int i = 0; i < PREY_LIMIT; i++) {
        if (!g_prey[i].isActive) continue;

        HPEN hPen = CreatePen(PS_SOLID, 1, g_prey[i].color);
        HPEN hOldPen = (HPEN)SelectObject(hDC, hPen);

        HBRUSH hBrush = CreateSolidBrush(g_prey[i].color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hDC, hBrush);
        
        int half = g_prey[i].size / 2;
        Ellipse(hDC, (int)g_prey[i].x - half, (int)g_prey[i].y - half, (int)g_prey[i].x + half, (int)g_prey[i].y + half);

        SelectObject(hDC, hOldPen);
        DeleteObject(hPen);
        SelectObject(hDC, hOldBrush);
        DeleteObject(hBrush);
    }
}

void DrawBullet(HDC hDC) {
    for (int i = 0; i < BULLET_LIMIT; i++) {
        if (!g_bullet[i].isActive) continue;

        HPEN hPen = CreatePen(PS_SOLID, 1, g_bullet[i].color);
        HPEN hOldPen = (HPEN)SelectObject(hDC, hPen);

        HBRUSH hBrush = CreateSolidBrush(g_bullet[i].color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hDC, hBrush);

        int half = g_bullet[i].size / 2;
        Ellipse(hDC, (int)g_bullet[i].x - half, (int)g_bullet[i].y - half, (int)g_bullet[i].x + half, (int)g_bullet[i].y + half);

        SelectObject(hDC, hOldPen);
        DeleteObject(hPen);
        SelectObject(hDC, hOldBrush);
        DeleteObject(hBrush);
    }
}

// 마우스 입력
void HandleLButtonDown(HWND hWnd, int x, int y) {
    float dx = x - g_pacman[0].x;
    float dy = y - g_pacman[0].y;
    float dist = sqrtf(dx * dx + dy * dy);

    if (dist <= (float)(g_pacman[0].size / 2.0f)) {
        int randDir = rand() % 4;
        switch (randDir) {
        case 0:
            g_pacman[0].dirX = 1; g_pacman[0].dirY = 0;
            g_pacman[0].dirRow = PACMAN_DIR_RIGHT;
            break;
        case 1:
            g_pacman[0].dirX = -1; g_pacman[0].dirY = 0;
            g_pacman[0].dirRow = PACMAN_DIR_LEFT;
            break;
        case 2:
            g_pacman[0].dirX = 0; g_pacman[0].dirY = 1;
            g_pacman[0].dirRow = PACMAN_DIR_DOWN;
            break;
        case 3:
            g_pacman[0].dirX = 0; g_pacman[0].dirY = -1;
            g_pacman[0].dirRow = PACMAN_DIR_UP;
            break;
        }
        g_pacman[0].isSpecialAnim = TRUE;
        LoadClickPacManImage();
        SetTimer(hWnd, TIMER_SPECIAL_ANIM, SPECIAL_TIMER_INTERVAL, NULL);

        InvalidateRect(hWnd, NULL, FALSE);
    }

}

void HandleRButtonDown(HWND hWnd, int x, int y) {
    for (int i = 0; i < OBSTACLE_LIMIT; i++) {
        POINT pt = { x,y };
        if (PtInRect(&g_obstacles[i].rect, pt)) {
            int moveX = (rand() % 41) - 20;
            int moveY = (rand() % 41) - 20;

            OffsetRect(&g_obstacles[i].rect, moveX, moveY);

            InvalidateRect(hWnd, NULL, FALSE);
            break;
        }
    }
}

// 타이머
void OnTimer(HWND hWnd, UINT_PTR id) {
    if (id == TIMER_PACMAN) {
        for (int i = 0; i < g_activePacmanCnt; i++) {
            UpdateGame(hWnd, &g_pacman[i]);
        }
        MovePacMan();
        SpawnPrey();
        MovePrey();
        ShootBullet();
        MoveBullet();
        UpdatePacManJump();

        HandleBulletObstacleCollision();
        HandleBulletPreyCollision();

        InvalidateRect(hWnd, NULL, FALSE);
    }
    if (id == TIMER_SPECIAL_ANIM) {
        g_pacman[0].isSpecialAnim = FALSE;
        KillTimer(hWnd, TIMER_SPECIAL_ANIM);
    }
}

// 키보드 입력
void HandleKey(HWND hWnd, int key) {
    switch (key) {
    case VK_LEFT: g_pacman[0].dirX = -1; g_pacman[0].dirY = 0; g_pacman[0].dirRow = PACMAN_DIR_LEFT; break;
    case VK_RIGHT: g_pacman[0].dirX = 1; g_pacman[0].dirY = 0; g_pacman[0].dirRow = PACMAN_DIR_RIGHT; break;
    case VK_UP: g_pacman[0].dirX = 0; g_pacman[0].dirY = -1; g_pacman[0].dirRow = PACMAN_DIR_UP; break;
    case VK_DOWN: g_pacman[0].dirX = 0; g_pacman[0].dirY = 1; g_pacman[0].dirRow = PACMAN_DIR_DOWN; break;
    case 'J': if (!g_pacman[0].isJumping) JumpPacMan(); break;
    case 'T': CopyPastePacMan(); break;
    case 'A': ExplodePreyAndRecreate(); break;
    case 'Q': DestroyWindow(hWnd); break;
    }
}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"PacMan";
LPCTSTR lpszWindowName = L"실습 5-6 팩맨";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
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
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_POPUP | WS_VISIBLE, 0, 0, screenW, screenH, NULL, NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }
    return Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    PAINTSTRUCT ps;
    HDC hDC;

    switch (message) {
    case WM_CREATE: {
        srand((unsigned int)time(NULL));
        Wnd_W = GetSystemMetrics(SM_CXSCREEN);
        Wnd_H = GetSystemMetrics(SM_CYSCREEN);

        LoadBgImage();
        LoadPacManImage();
        InitPacMan();
        InitObstacle();
        InitPrey();
        InitBullet();

        SetTimer(hWnd, TIMER_PACMAN, PACMAN_FRAME, NULL);
        break;
    }

    case WM_TIMER:
        OnTimer(hWnd, (UINT_PTR)wParam);
        break;

    case WM_KEYDOWN:
        HandleKey(hWnd, (int)wParam);
        break;

    case WM_LBUTTONDOWN:
        HandleLButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_RBUTTONDOWN:
        HandleRButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_PAINT: {
        hDC = BeginPaint(hWnd, &ps);
        DrawGame(hWnd, hDC);
        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
        if (g_hBgBmp) DeleteObject(g_hBgBmp);
        if (g_hPmBmp) DeleteObject(g_hPmBmp);
        KillTimer(hWnd, TIMER_PACMAN);
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}