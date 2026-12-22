#include <windows.h>
#include <math.h>
#include <time.h>

#pragma comment(lib, "msimg32.lib")

#define TIMER_GAME_LOOP 1

// 몬스터 종류 정의
enum MonsterType { MONSTER_GROUND = 0, MONSTER_AIR };
// 캐릭터 상태 정의
enum PlayerState { STATE_NORMAL = 0, STATE_CROUCH, STATE_JUMP, STATE_EXPLODE };

// 구조체 선언
typedef struct {
    float x, y;
    float z;            // 점프 높이
    float jumpVec;
    float dx;
    int state;          // PlayerState
    int frame;          // 애니메이션 프레임
    int size;
    int explodeFrame;   // 폭발 애니메이션 전용 프레임
} CHARACTER;

typedef struct {
    float x, y;
    int type;           // MonsterType
    int frame;
    int size;
    BOOL isActive;
} MONSTER;

typedef struct {
    float x, y;
    int frame;
    BOOL isActive; // 현재 폭발이 재생 중인지 여부
} EXPLODE_EFFECT;

// 글로벌 변수
CHARACTER g_player;
MONSTER g_monsters[2]; // 2종류의 몬스터
EXPLODE_EFFECT g_explode;

// 스크롤 좌표
float g_skyScrollX = 0;
float g_groundScrollX = 0;

// 비트맵 핸들 (실제 리소스에 맞게 로드 필요)
HBITMAP g_hBmpSky;
int g_skyW, g_skyH;

HBITMAP g_hBmpGround;
int g_groundW, g_groundH;

HBITMAP g_hBmpPlayer;
int g_playerW, g_playerH;

HBITMAP g_hBmpMonster;
int g_monsterW, g_monsterH;

HBITMAP g_hBmpExplode;
int g_explodeW, g_explodeH;

// 함수 선언
void LoadBgImage();
void LoadGroundImage();
void LoadPlayerImage();
void LoadMonsterImage();
void LoadExplodeImage();
void InitGame();
void UpdateGame();
void DrawGame(HDC hDC);
void DrawSky(HDC hDC);
void DrawGround(HDC hDC);
void DrawPlayer(HDC hDC);
void DrawMonster(HDC hDC);
void DrawExplode(HDC hDC);

// 이미지 로드
void LoadBgImage() {
    g_hBmpSky = (HBITMAP)LoadImage(NULL, L"cloud.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBmpSky) {
        BITMAP skyBmp;
        GetObject(g_hBmpSky, sizeof(BITMAP), &skyBmp);

        g_skyW = skyBmp.bmWidth;
        g_skyH = skyBmp.bmHeight;
    }
}

void LoadGroundImage() {
    g_hBmpGround = (HBITMAP)LoadImage(NULL, L"tile1.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBmpGround) {
        BITMAP groundBmp;
        GetObject(g_hBmpGround, sizeof(BITMAP), &groundBmp);

        g_groundW = groundBmp.bmWidth;
        g_groundH = groundBmp.bmHeight;
    }
}

void LoadPlayerImage() {
    g_hBmpPlayer = (HBITMAP)LoadImage(NULL, L"04Knight.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBmpPlayer) {
        BITMAP playerBmp;
        GetObject(g_hBmpPlayer, sizeof(BITMAP), &playerBmp);

        g_playerW = playerBmp.bmWidth / 8;
        g_playerH = playerBmp.bmHeight;
    }
}

void LoadMonsterImage() {
    g_hBmpMonster = (HBITMAP)LoadImage(NULL, L"monster.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBmpMonster) {
        BITMAP monsterBmp;
        GetObject(g_hBmpMonster, sizeof(BITMAP), &monsterBmp);

        g_monsterW = monsterBmp.bmWidth / 5;
        g_monsterH = monsterBmp.bmHeight;
    }
}

void LoadExplodeImage() {
    g_hBmpExplode= (HBITMAP)LoadImage(NULL, L"explode.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    if (g_hBmpExplode) {
        BITMAP explodeBmp;
        GetObject(g_hBmpExplode, sizeof(BITMAP), &explodeBmp);

        g_explodeW = explodeBmp.bmWidth;
        g_explodeH = explodeBmp.bmHeight;
    }
}

void DrawSky(HDC hDC) {
    if (g_hBmpSky) {
        int scrollX = (int)g_skyScrollX;

        HDC hSkyDC = CreateCompatibleDC(hDC);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hSkyDC, g_hBmpSky);
        
        TransparentBlt(hDC, scrollX, 0, 800, 450, hSkyDC, 0, 0, g_skyW, g_skyH, RGB(255, 255, 255));

        TransparentBlt(hDC, scrollX + 800, 0, 800, 450, hSkyDC, 0, 0, g_skyW, g_skyH, RGB(255, 255, 255));

        SelectObject(hSkyDC, hOldBmp);
        DeleteDC(hSkyDC);
    }
}

void DrawGround(HDC hDC) {
    if (g_hBmpGround) {
        int scrollX = (int)g_groundScrollX;

        HDC hGroundDC = CreateCompatibleDC(hDC);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hGroundDC, g_hBmpGround);

        TransparentBlt(hDC, scrollX, 450, 800, 150, hGroundDC, 0, 0, g_groundW, g_groundH, RGB(255, 255, 255));

        TransparentBlt(hDC, scrollX + 800, 450, 800, 150, hGroundDC, 0, 0, g_groundW, g_groundH, RGB(255, 255, 255));

        SelectObject(hGroundDC, hOldBmp);
        DeleteDC(hGroundDC);
    }
}

void DrawPlayer(HDC hDC) {
    if (g_hBmpPlayer) {
        int srcX = g_player.frame * g_playerW;
        int srcY = 0;

        int drawW = (int)g_playerW * 2.0f;
        int drawH = (int)g_playerH * 2.0f;

        int centerX = (int)g_player.x;
        int centerY = (int)g_player.y - (int)g_player.z;

        if (g_player.state == STATE_CROUCH) {
            drawH = (int)(g_playerH * 0.5f);
            centerY = (int)g_player.y + (g_playerH / 2) - (drawH / 2);
        }

        int destX = centerX - (drawW / 2);
        int destY = centerY - (drawH / 2);

        HDC hPlayerDC = CreateCompatibleDC(hDC);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hPlayerDC, g_hBmpPlayer);

        TransparentBlt(hDC, destX, destY, drawW, drawH, hPlayerDC, srcX, srcY, g_playerW, g_playerH, RGB(255, 255, 255));

        SelectObject(hPlayerDC, hOldBmp);
        DeleteDC(hPlayerDC);
    }
}

void DrawMonster(HDC hDC) {
    if (g_hBmpMonster) {
        HDC hMonsterDC = CreateCompatibleDC(hDC);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hMonsterDC, g_hBmpMonster);

        for (int i = 0; i < 2; i++) {
            int srcX = g_monsters[i].frame * g_monsterW;
            int srcY = 0;

            int drawW = (int)(g_monsterW * 0.6f);
            int drawH = (int)(g_monsterH * 0.6f);

            int destX = (int)g_monsters[i].x - (drawW / 2);
            int destY = (int)g_monsters[i].y - (drawH / 2);

            TransparentBlt(hDC, destX, destY, drawW, drawH, hMonsterDC, srcX, srcY, g_monsterW, g_monsterH, RGB(255, 255, 255));
        }

        SelectObject(hMonsterDC, hOldBmp);
        DeleteDC(hMonsterDC);
    }
}

void DrawExplode(HDC hDC) {
    if (g_hBmpExplode) {
        int srcX = g_explode.frame * g_explodeW;
        int srcY = 0;

        int drawW = (int)(g_explodeW * 1.2f);
        int drawH = (int)(g_explodeH * 1.2f);

        int destX = (int)g_player.x - (drawW / 2);
        int destY = (int)g_player.y - (drawH / 2) - (int)g_player.z;

        HDC hExplodeDC = CreateCompatibleDC(hDC);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hExplodeDC, g_hBmpExplode);

        TransparentBlt(hDC, destX, destY, drawW, drawH, hExplodeDC, srcX, srcY, g_explodeW, g_explodeH, RGB(255, 255, 255));

        SelectObject(hExplodeDC, hOldBmp);
        DeleteDC(hExplodeDC);
    }
}

void InitGame() {
    // 플레이어 초기화 (우측 배치)
    g_player.x = 600.0f;
    g_player.y = 450.0f; // 땅 높이 기준점
    g_player.z = 0.0f;
    g_player.jumpVec = 0.0f;
    g_player.dx = 0.0f;
    g_player.state = STATE_NORMAL;
    g_player.frame = 0;
    g_player.size = 60;
    g_player.explodeFrame = 0;

    g_explode.x = 0;
    g_explode.y = 0;
    g_explode.frame = 0;
    g_explode.isActive = FALSE;

    // 몬스터 초기화 (좌측 스폰)
    for (int i = 0; i < 2; i++) {
        g_monsters[i].x = (float)(-(i * 300)); // 순차적으로 다가오게 스폰 간격 조정
        g_monsters[i].type = i; // 0: 지상, 1: 공중
        g_monsters[i].y = (i == MONSTER_GROUND) ? 450.0f : 420.0f; // 공중 몬스터는 높게 배치
        g_monsters[i].frame = 0;
        g_monsters[i].size = 35;
        g_monsters[i].isActive = TRUE;
    }
}

void UpdateGame() {
    // 1. 배경 스크롤 처리 (하늘은 빠르게, 땅은 천천히)
    g_skyScrollX -= 12.0f;
    if (g_skyScrollX <= -800.0f) g_skyScrollX = 0;

    g_groundScrollX -= 2.0f;
    if (g_groundScrollX <= -800.0f) g_groundScrollX = 0;

    // 2. 플레이어 애니메이션 및 점프 처리
    if (g_explode.isActive) {
        g_player.explodeFrame++;
        if (g_player.explodeFrame > 10) { // 폭발 애니메이션 끝나면 리셋
            g_explode.isActive = FALSE;
        }
    }

    // 3. [비동기 키 입력 처리] 동시 키 입력 및 dx 조절
    BOOL isLeftPressed = (GetAsyncKeyState(VK_LEFT) & 0x8000);
    BOOL isRightPressed = (GetAsyncKeyState(VK_RIGHT) & 0x8000);
    BOOL isDownPressed = (GetAsyncKeyState(VK_DOWN) & 0x8000); // 소문자 j는 윈도우 기본 매핑 문제로 화살표 아래/대문자 J 권장
    BOOL isJumpPressed = (GetAsyncKeyState('J') & 0x8000); // 대문자 'J' 키를 점프로 사용 시

    // 좌우 가속 연산
    if (isLeftPressed) {
        g_player.dx -= 1.5f; // 왼쪽 가속도
        if (g_player.dx < -8.0f) g_player.dx = -8.0f; // 최대 속도 제한
    }
    else if (isRightPressed) {
        g_player.dx += 1.5f; // 오른쪽 가속도
        if (g_player.dx > 8.0f) g_player.dx = 8.0f; // 최대 속도 제한
    }
    else {
        // 아무 키도 안 누르면 마찰력에 의해 서서히 멈춤
        g_player.dx *= 0.8f;
        if (fabs(g_player.dx) < 0.1f) g_player.dx = 0.0f;
    }

    // 엎드리기 상태 체크 (동시 입력 처리: 이동하면서도 엎드릴 수 있음)
    if (isDownPressed && g_player.state == STATE_NORMAL) {
        g_player.state = STATE_CROUCH;
    }
    else if (!isDownPressed && g_player.state == STATE_CROUCH) {
        g_player.state = STATE_NORMAL; // 키를 떼면 원상복구
    }

    // 실시간 계산된 dx 속도를 x 좌표에 반영
    g_player.x += g_player.dx;

    // 화면 밖으로 나가지 못하게 제한
    if (g_player.x < 50.0f) { g_player.x = 50.0f; g_player.dx = 0; }
    if (g_player.x > 750.0f) { g_player.x = 750.0f; g_player.dx = 0; }

    g_player.frame = (g_player.frame + 1) % 8; // 대기/달리기 4프레임 예시

    if (g_player.state == STATE_JUMP) {
        g_player.z += g_player.jumpVec;
        g_player.jumpVec -= 1.5f; // 중력 가속도 효과

        if (g_player.z <= 0.0f) {
            g_player.z = 0.0f;
            g_player.state = STATE_NORMAL;
        }
    }

    // 4. 몬스터 이동 및 스크롤 (왼쪽 -> 오른쪽)
    for (int i = 0; i < 2; i++) {
        g_monsters[i].x += 7.0f; // 몬스터 속도
        g_monsters[i].frame = (g_monsters[i].frame + 1) % 5;

        // 화면 오른쪽 가장자리를 벗어나면 다시 왼쪽 밖에서 리스폰
        if (g_monsters[i].x > 800) {
            g_monsters[i].x = -100.0f;
            g_monsters[i].type = rand() % 2; // 바닥형/공중형 랜덤 전환
            g_monsters[i].y = (g_monsters[i].type == MONSTER_GROUND) ? 450.0f : 420.0f;
        }

        // 4. 충돌 판정 (Rect 기반 또는 거리 기반)
        // 현재 캐릭터의 실시간 좌표 계산 (z값 반영)
        float pLeft = g_player.x - (g_player.size / 2);
        float pRight = g_player.x + (g_player.size / 2);
        float pTop = g_player.y - (g_player.size / 2) - g_player.z;
        float pBottom = g_player.y + (g_player.size / 2) - g_player.z;

        // 엎드린 상태라면 상단 충돌 판정 박스를 대폭 낮춤
        if (g_player.state == STATE_CROUCH) {
            pTop = g_player.y;
        }

        float mLeft = g_monsters[i].x - (g_monsters[i].size / 2);
        float mRight = g_monsters[i].x + (g_monsters[i].size / 2);
        float mTop = g_monsters[i].y - (g_monsters[i].size / 2);
        float mBottom = g_monsters[i].y + (g_monsters[i].size / 2);

        RECT prc = { (int)pLeft, (int)pTop, (int)pRight, (int)pBottom };
        RECT mrc = { (int)mLeft, (int)mTop, (int)mRight, (int)mBottom };
        RECT dummy;

        // 두 사각형 박스가 겹치면 충돌!
        if (IntersectRect(&dummy, &prc, &mrc)) {
            if (!g_explode.isActive) {
                g_explode.isActive = TRUE;
                g_explode.frame = 0;
                // 부딪힌 순간의 플레이어 실시간 위치(z값 포함)를 저장
                g_explode.x = g_player.x;
                g_explode.y = g_player.y - g_player.z;
            }
        }
    }
}

void DrawGame(HDC hDC) {
    if (g_hBmpSky) {
        HBRUSH hSkyBrush = CreateSolidBrush(RGB(135, 206, 235));

        RECT rect = { 0,0,800,600 };
        FillRect(hDC, &rect, hSkyBrush);
        DrawSky(hDC);

        DeleteObject(hSkyBrush);
    }

    DrawGround(hDC);
    DrawMonster(hDC);
    DrawPlayer(hDC);
        
    if (g_explode.isActive)
        DrawExplode(hDC);
}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"JumpActionGame";
LPCTSTR lpszWindowName = L"실습 5 - 7: 점프 캐릭터 게임";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    int screenW = 800;
    int screenH = 600;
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
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, screenW, screenH, NULL, NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }
    return Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        srand((unsigned int)time(NULL));
        LoadBgImage();
        LoadGroundImage();
        LoadPlayerImage();
        LoadMonsterImage();
        LoadExplodeImage();
        InitGame();
        SetTimer(hWnd, TIMER_GAME_LOOP, 16, NULL); // 약 33프레임 루프
        return 0;

    case WM_TIMER:
        if (wParam == TIMER_GAME_LOOP) {
            UpdateGame();
            InvalidateRect(hWnd, NULL, FALSE); // 더블 버퍼링 사용 권장
        }
        return 0;

    case WM_KEYDOWN:
        switch (wParam) {
        case 'J': // 대문자 J: 점프
            if (g_player.state != STATE_JUMP) {
                g_player.state = STATE_JUMP;
                g_player.jumpVec = 18.0f;
                g_player.z = 0.0f;
            }
            break;
        case VK_DOWN: // 화살표 아래키도 엎드리기 기능으로 추가 편의성 제공
            if (g_player.state == STATE_NORMAL) {
                g_player.state = STATE_CROUCH;
            }
            break;
        case 'Q':
            DestroyWindow(hWnd);
            break;
        }
        return 0;

    case WM_KEYUP:
        // 키를 떼면 엎드린 상태를 해제하여 원상복구
        if (wParam == VK_DOWN) {
            if (g_player.state == STATE_CROUCH) {
                g_player.state = STATE_NORMAL;
            }
        }
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hDC = BeginPaint(hWnd, &ps);

        // [더블 버퍼링 적용] 5장 실습 필수 요소 (화면 깜빡임 방지)
        HDC hMemDC = CreateCompatibleDC(hDC);
        HBITMAP hBlankBmp = CreateCompatibleBitmap(hDC, 800, 600);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hMemDC, hBlankBmp);

        // 게임 그리기
        DrawGame(hMemDC);

        // 고속 복사
        BitBlt(hDC, 0, 0, 800, 600, hMemDC, 0, 0, SRCCOPY);

        SelectObject(hMemDC, hOldBmp);
        DeleteObject(hBlankBmp);
        DeleteDC(hMemDC);

        EndPaint(hWnd, &ps);
    }
    return 0;

    case WM_DESTROY:
        KillTimer(hWnd, TIMER_GAME_LOOP);
        // 로드한 비트맵 해제
        if (g_hBmpSky) DeleteObject(g_hBmpSky);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}