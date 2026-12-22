#include <windows.h>

// --- 상수 정의 ---
#define GRID_SIZE 15        // 그리드 가로세로 칸 수 (15x15)
#define MAP_COUNT 3        // 횡으로 연결될 총 맵 개수
#define CELL_SIZE 40        // 그리드 한 칸의 픽셀 크기 (40x40)
#define BOARD_WIDTH (GRID_SIZE * CELL_SIZE)  // 화면 창 가로 너비 (600 픽셀)
#define BOARD_HEIGHT (GRID_SIZE * CELL_SIZE) // 화면 창 세로 높이 (600 픽셀)

// ★ 변경 포인트 1: 전체 게임 월드의 총 가로 길이 정의 (600 * 3 = 1800 픽셀)
#define WORLD_WIDTH (BOARD_WIDTH * MAP_COUNT) 

// --- 컨트롤 및 타이머 ID 정의 ---
#define IDC_BTN_LEFT     101
#define IDC_BTN_RIGHT    102
#define IDC_LIST_BG      103
#define IDC_BTN_TILE_0   110 
#define IDC_BTN_TILE_1   111
#define IDC_BTN_TILE_2   112
#define IDC_BTN_TILE_3   113
#define IDC_BTN_TILE_4   114
#define IDC_BTN_TILE_5   115
#define IDC_BTN_ERASE    120 
#define IDC_BTN_TEST     121 

#define TIMER_PHYSICS    2   

// =========================================================================
//  ★ 이미지 파일명 및 경로 설정 ★
// =========================================================================
const wchar_t* FILE_BACKGROUNDS[3] = {
    L"obstacle.bmp",  // 배경 1 파일명 [cite: 414]
    L"background_garden.bmp",  // 배경 2 파일명 [cite: 414]
    L"pacman_bg_image.bmp"   // 배경 3 파일명 [cite: 414]
};

const wchar_t* FILE_TILES[6] = {
    L"tile1.bmp",        // 점프 발판 1 파일명 
    L"block_4.bmp",        // 점프 발판 2 파일명 
    L"block_8.bmp",        // 점프 발판 3 파일명 
    L"block_16.bmp",        // 점프 발판 4 파일명 
    L"block_32.bmp",        // 점프 발판 5 파일명 
    L"block_64.bmp"         // 점프 발판 6 파일명 
};

// --- 글로벌 상태 변수 ---
int g_currentMap = 0;       // 편집 모드에서 현재 보고 있는 구역 (0 ~ 2)
int g_selectedTile = 0;
bool g_isTestMode = false;
int g_selectedBG[MAP_COUNT] = { 0, 0, 0 };

// 3차원 맵 데이터 배열: [맵인덱스][Y축][X축]
int g_mapData[MAP_COUNT][GRID_SIZE][GRID_SIZE] = { 0 };

HBITMAP hRealBG[3] = { NULL };
HBITMAP hRealTiles[6] = { NULL };

// --- ★ 변경 포인트 2: 횡스크롤 물리 연산 변수를 '월드 좌표계'로 전환 ---
float g_playerX = 40.0f;        // 이제 0 ~ 1800 사이의 절대적 월드 좌표를 가집니다.
float g_playerY = 0.0f;
float g_velocityY = 0.0f;
bool g_isGrounded = false;

float g_cameraX = 0.0f;         // 실시간 카메라 스크롤 변수 (화면의 좌측 상단 월드 X좌표)

const int g_playerSize = 24;
const float GRAVITY = 0.6f;
const float JUMP_FORCE = -11.0f;
const float MOVE_SPEED = 5.0f;  // 부드러운 스크롤을 위해 속도 소폭 상향

// 함수 선언
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void LoadAllImages();
bool IsColliding(float worldX, float worldY, int size, int* outGridX, int* outGridY);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"MapToolWindowClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

    HWND hwnd = CreateWindow(L"MapToolWindowClass", L"간단한 맵툴 만들기 (실습 8장 - 스크롤 카메라 및 경계 고정)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 920, 650, NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE);
    static HWND hListbox, hTileButtons[6], hBtnErase, hBtnTest;

    switch (message) {
    case WM_CREATE:
        LoadAllImages();

        CreateWindow(L"button", L"◀", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 620, 20, 40, 40, hwnd, (HMENU)IDC_BTN_LEFT, hInst, NULL);
        CreateWindow(L"button", L"▶", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 670, 20, 40, 40, hwnd, (HMENU)IDC_BTN_RIGHT, hInst, NULL);

        hListbox = CreateWindow(L"listbox", NULL, WS_CHILD | WS_VISIBLE | WS_BORDER | LBS_NOTIFY, 620, 80, 260, 80, hwnd, (HMENU)IDC_LIST_BG, hInst, NULL);
        SendMessage(hListbox, LB_ADDSTRING, 0, (LPARAM)L"배경 테마 1");
        SendMessage(hListbox, LB_ADDSTRING, 0, (LPARAM)L"배경 테마 2");
        SendMessage(hListbox, LB_ADDSTRING, 0, (LPARAM)L"배경 테마 3");
        SendMessage(hListbox, LB_SETCURSEL, g_selectedBG[g_currentMap], 0);

        for (int i = 0; i < 6; i++) {
            int posX = 620 + (i % 3) * 75;
            int posY = 180 + (i / 3) * 75;
            hTileButtons[i] = CreateWindow(L"button", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_BITMAP, posX, posY, 70, 70, hwnd, (HMENU)(IDC_BTN_TILE_0 + i), hInst, NULL);
            if (hRealTiles[i] != NULL) SendMessage(hTileButtons[i], BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hRealTiles[i]);
        }

        hBtnErase = CreateWindow(L"button", L"발판 취소 (지우개)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 620, 340, 220, 40, hwnd, (HMENU)IDC_BTN_ERASE, hInst, NULL);
        hBtnTest = CreateWindow(L"button", L"테스트 실행 (그리드 OFF)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 620, 400, 220, 40, hwnd, (HMENU)IDC_BTN_TEST, hInst, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_LIST_BG && HIWORD(wParam) == LBN_SELCHANGE) {
            g_selectedBG[g_currentMap] = SendMessage(hListbox, LB_GETCURSEL, 0, 0);
            InvalidateRect(hwnd, NULL, TRUE);
        }

        switch (LOWORD(wParam)) {
        case IDC_BTN_LEFT:
            if (g_currentMap > 0) { g_currentMap--; SendMessage(hListbox, LB_SETCURSEL, g_selectedBG[g_currentMap], 0); InvalidateRect(hwnd, NULL, TRUE); }
            break;
        case IDC_BTN_RIGHT:
            if (g_currentMap < MAP_COUNT - 1) { g_currentMap++; SendMessage(hListbox, LB_SETCURSEL, g_selectedBG[g_currentMap], 0); InvalidateRect(hwnd, NULL, TRUE); }
            break;
        case IDC_BTN_ERASE: g_selectedTile = -1; break;

        case IDC_BTN_TEST:
            g_isTestMode = !g_isTestMode;
            if (g_isTestMode) {
                SetWindowText(hBtnTest, L"편집 모드로 돌아가기");
                g_playerX = 40.0f; g_playerY = 0.0f; g_velocityY = 0.0f; g_isGrounded = false; g_cameraX = 0.0f;
                SetTimer(hwnd, TIMER_PHYSICS, 16, NULL);
            }
            else {
                SetWindowText(hBtnTest, L"테스트 실행 (그리드 OFF)");
                KillTimer(hwnd, TIMER_PHYSICS);
            }
            InvalidateRect(hwnd, NULL, TRUE);
            break;

        default:
            if (LOWORD(wParam) >= IDC_BTN_TILE_0 && LOWORD(wParam) <= IDC_BTN_TILE_5) g_selectedTile = LOWORD(wParam) - IDC_BTN_TILE_0;
            break;
        }
        break;

    case WM_LBUTTONDOWN:
    case WM_MOUSEMOVE:
        if (!g_isTestMode && (wParam & MK_LBUTTON)) {
            int mouseX = LOWORD(lParam); int mouseY = HIWORD(lParam);
            if (mouseX >= 0 && mouseX < BOARD_WIDTH && mouseY >= 0 && mouseY < BOARD_HEIGHT) {
                int gridX = mouseX / CELL_SIZE; int gridY = mouseY / CELL_SIZE;
                if (g_selectedTile == -1) g_mapData[g_currentMap][gridY][gridX] = 0;
                else g_mapData[g_currentMap][gridY][gridX] = g_selectedTile + 1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        break;

    case WM_TIMER:
        if (wParam == TIMER_PHYSICS && g_isTestMode) {
            int hitX = 0, hitY = 0;

            // X축 좌우 이동 및 전체 월드 벽 충돌
            if (GetAsyncKeyState(VK_LEFT) & 0x8000) {
                g_playerX -= MOVE_SPEED;
                if (g_playerX < 0) g_playerX = 0; // 왼쪽 월드 끝 제한
                if (IsColliding(g_playerX, g_playerY, g_playerSize, &hitX, &hitY)) {
                    g_playerX = (float)((hitX + 1) * CELL_SIZE);
                }
            }
            if (GetAsyncKeyState(VK_RIGHT) & 0x8000) {
                g_playerX += MOVE_SPEED;
                if (g_playerX + g_playerSize > WORLD_WIDTH) g_playerX = (float)(WORLD_WIDTH - g_playerSize); // 오른쪽 월드 끝 제한
                if (IsColliding(g_playerX, g_playerY, g_playerSize, &hitX, &hitY)) {
                    g_playerX = (float)(hitX * CELL_SIZE - g_playerSize);
                }
            }

            // Y축 상하 점프 및 중력 처리
            if ((GetAsyncKeyState(VK_UP) & 0x8000) && g_isGrounded) { g_velocityY = JUMP_FORCE; g_isGrounded = false; }
            g_velocityY += GRAVITY; g_playerY += g_velocityY; g_isGrounded = false;

            if (IsColliding(g_playerX, g_playerY, g_playerSize, &hitX, &hitY)) {
                if (g_velocityY > 0.0f) { g_playerY = (float)(hitY * CELL_SIZE - g_playerSize); g_velocityY = 0.0f; g_isGrounded = true; }
                else if (g_velocityY < 0.0f) { g_playerY = (float)((hitY + 1) * CELL_SIZE); g_velocityY = 0.0f; }
            }
            if (g_playerY + g_playerSize > BOARD_HEIGHT) { g_playerY = (float)(BOARD_HEIGHT - g_playerSize); g_velocityY = 0.0f; g_isGrounded = true; }

            // -----------------------------------------------------------------
            // ★ 변경 포인트 3: 카메라 위치 계산 및 맵 끝 정지 알고리즘
            // -----------------------------------------------------------------
            // 플레이어 중심 정렬: 플레이어의 중심 위치에서 화면 절반 크기를 뺍니다.
            g_cameraX = g_playerX + (g_playerSize / 2.0f) - (BOARD_WIDTH / 2.0f);

            // [맵 끝 예외 처리] 카메라가 절대 맵 밖으로 나가지 못하게 제한(클램핑)
            if (g_cameraX < 0) {
                g_cameraX = 0; // 왼쪽 맵 끝에 닿으면 카메라 멈춤
            }
            if (g_cameraX > WORLD_WIDTH - BOARD_WIDTH) {
                g_cameraX = (float)(WORLD_WIDTH - BOARD_WIDTH); // 오른쪽 맵 끝에 닿으면 카메라 멈춤
            }

            // 현재 플레이어가 위치한 월드 구역을 계산하여 우측 UI(리스트박스)와 동기화
            int currentRoom = (int)(g_playerX + g_playerSize / 2) / BOARD_WIDTH;
            if (currentRoom >= 0 && currentRoom < MAP_COUNT && currentRoom != g_currentMap) {
                g_currentMap = currentRoom;
                SendMessage(hListbox, LB_SETCURSEL, g_selectedBG[g_currentMap], 0);
            }

            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        HDC hMemDC = CreateCompatibleDC(hdc);
        HBITMAP hMemBitmap = CreateCompatibleBitmap(hdc, BOARD_WIDTH, BOARD_HEIGHT);
        HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hMemBitmap);

        if (!g_isTestMode) {
            // [편집 모드] 카메라 미적용 - 기존 단일 구역 출력 방식 유지
            int currentBG = g_selectedBG[g_currentMap];
            if (hRealBG[currentBG] != NULL) {
                HDC hBgDC = CreateCompatibleDC(hdc); HBITMAP hOldBg = (HBITMAP)SelectObject(hBgDC, hRealBG[currentBG]);
                BitBlt(hMemDC, 0, 0, BOARD_WIDTH, BOARD_HEIGHT, hBgDC, 0, 0, SRCCOPY);
                SelectObject(hBgDC, hOldBg); DeleteDC(hBgDC);
            }
            else {
                HBRUSH hBrush = CreateSolidBrush(currentBG == 0 ? RGB(210, 240, 255) : (currentBG == 1 ? RGB(240, 255, 210) : RGB(255, 220, 240)));
                RECT rect = { 0, 0, BOARD_WIDTH, BOARD_HEIGHT }; FillRect(hMemDC, &rect, hBrush); DeleteObject(hBrush);
            }

            HDC hTileDC = CreateCompatibleDC(hdc);
            for (int y = 0; y < GRID_SIZE; y++) {
                for (int x = 0; x < GRID_SIZE; x++) {
                    int tileType = g_mapData[g_currentMap][y][x];
                    if (tileType > 0) {
                        int tIdx = tileType - 1;
                        if (hRealTiles[tIdx] != NULL) {
                            HBITMAP hOldTile = (HBITMAP)SelectObject(hTileDC, hRealTiles[tIdx]);
                            BitBlt(hMemDC, x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE, hTileDC, 0, 0, SRCCOPY);
                            SelectObject(hTileDC, hOldTile);
                        }
                        else {
                            HBRUSH hBrush = CreateSolidBrush(RGB(139, 69, 19)); RECT r = { x * CELL_SIZE, y * CELL_SIZE, (x + 1) * CELL_SIZE, (y + 1) * CELL_SIZE };
                            FillRect(hMemDC, &r, hBrush); DeleteObject(hBrush);
                        }
                    }
                }
            }
            DeleteDC(hTileDC);

            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(120, 120, 120)); HPEN hOldPen = (HPEN)SelectObject(hMemDC, hPen);
            for (int i = 0; i <= GRID_SIZE; i++) {
                MoveToEx(hMemDC, i * CELL_SIZE, 0, NULL); LineTo(hMemDC, i * CELL_SIZE, BOARD_HEIGHT);
                MoveToEx(hMemDC, 0, i * CELL_SIZE, NULL); LineTo(hMemDC, BOARD_WIDTH, i * CELL_SIZE);
            }
            SelectObject(hMemDC, hOldPen); DeleteObject(hPen);

            wchar_t statusText[50]; wsprintf(statusText, L"현재 구역: [ %d / %d ] (편집 중)", g_currentMap + 1, MAP_COUNT);
            TextOut(hMemDC, 10, BOARD_HEIGHT - 30, statusText, lstrlen(statusText));
        }
        else {
            // -----------------------------------------------------------------
            // ★ 변경 포인트 4: [테스트 모드] 실시간 스크롤 카메라 렌더링 시스템
            // -----------------------------------------------------------------
            // 1. 연속된 배경 그리기 (각 구역의 배경판을 카메라 오프셋만큼 밀어서 출력)
            for (int m = 0; m < MAP_COUNT; m++) {
                int bgWorldX = m * BOARD_WIDTH;
                int bgScreenX = bgWorldX - (int)g_cameraX; // 스크롤 차감

                if (bgScreenX + BOARD_WIDTH > 0 && bgScreenX < BOARD_WIDTH) { // 화면 내부 컬링 검사
                    int bgIdx = g_selectedBG[m];
                    if (hRealBG[bgIdx] != NULL) {
                        HDC hBgDC = CreateCompatibleDC(hdc); HBITMAP hOldBg = (HBITMAP)SelectObject(hBgDC, hRealBG[bgIdx]);
                        BitBlt(hMemDC, bgScreenX, 0, BOARD_WIDTH, BOARD_HEIGHT, hBgDC, 0, 0, SRCCOPY);
                        SelectObject(hBgDC, hOldBg); DeleteDC(hBgDC);
                    }
                    else {
                        HBRUSH hBrush = CreateSolidBrush(bgIdx == 0 ? RGB(210, 240, 255) : (bgIdx == 1 ? RGB(240, 255, 210) : RGB(255, 220, 240)));
                        RECT rect = { bgScreenX, 0, bgScreenX + BOARD_WIDTH, BOARD_HEIGHT }; FillRect(hMemDC, &rect, hBrush); DeleteObject(hBrush);
                    }
                }
            }

            // 2. 월드 전체의 타일 연속 그리기
            HDC hTileDC = CreateCompatibleDC(hdc);
            for (int m = 0; m < MAP_COUNT; m++) {
                for (int y = 0; y < GRID_SIZE; y++) {
                    for (int x = 0; x < GRID_SIZE; x++) {
                        int tileType = g_mapData[m][y][x];
                        if (tileType > 0) {
                            int tileWorldX = (m * GRID_SIZE + x) * CELL_SIZE;
                            int tileScreenX = tileWorldX - (int)g_cameraX; // 카메라 값 차감

                            if (tileScreenX + CELL_SIZE > 0 && tileScreenX < BOARD_WIDTH) {
                                int tIdx = tileType - 1;
                                if (hRealTiles[tIdx] != NULL) {
                                    HBITMAP hOldTile = (HBITMAP)SelectObject(hTileDC, hRealTiles[tIdx]);
                                    BitBlt(hMemDC, tileScreenX, y * CELL_SIZE, CELL_SIZE, CELL_SIZE, hTileDC, 0, 0, SRCCOPY);
                                    SelectObject(hTileDC, hOldTile);
                                }
                                else {
                                    HBRUSH hBrush = CreateSolidBrush(RGB(139, 69, 19));
                                    RECT r = { tileScreenX, y * CELL_SIZE, tileScreenX + CELL_SIZE, (y + 1) * CELL_SIZE };
                                    FillRect(hMemDC, &r, hBrush); DeleteObject(hBrush);
                                }
                            }
                        }
                    }
                }
            }
            DeleteDC(hTileDC);

            // 3. 플레이어 월드 위치를 화면 위치로 변환하여 그리기
            HBRUSH hPlayerBrush = CreateSolidBrush(RGB(255, 0, 0));
            HBRUSH hOldPlayerBrush = (HBRUSH)SelectObject(hMemDC, hPlayerBrush);

            int px = (int)g_playerX - (int)g_cameraX; // 화면상 플레이어 X
            int py = (int)g_playerY;
            Ellipse(hMemDC, px, py, px + g_playerSize, py + g_playerSize);

            SelectObject(hMemDC, hOldPlayerBrush); DeleteObject(hPlayerBrush);

            wchar_t testInfo[] = L"테스트 모드";
            TextOut(hMemDC, 10, 10, testInfo, lstrlen(testInfo));
        }

        BitBlt(hdc, 0, 0, BOARD_WIDTH, BOARD_HEIGHT, hMemDC, 0, 0, SRCCOPY);
        SelectObject(hMemDC, hOldBitmap); DeleteObject(hMemBitmap); DeleteDC(hMemDC);
        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        for (int i = 0; i < 3; i++) if (hRealBG[i]) DeleteObject(hRealBG[i]);
        for (int i = 0; i < 6; i++) if (hRealTiles[i]) DeleteObject(hRealTiles[i]);
        KillTimer(hwnd, TIMER_PHYSICS); PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hwnd, message, wParam, lParam);
}

// -----------------------------------------------------------------------------
// ★ 변경 포인트 5: 월드 전체 격자(0 ~ 45칸)를 추적할 수 있는 충돌 검사 확장
// -----------------------------------------------------------------------------
bool IsColliding(float worldX, float worldY, int size, int* outGridX, int* outGridY) {
    // 절대 월드 밖 경계선 예외 충돌 차단
    if (worldX < 0 || worldX + size > WORLD_WIDTH || worldY < 0 || worldY + size > BOARD_HEIGHT) return false;

    // 월드 단위의 전체 그리드 번호 추출 (0 ~ 44번 칸)
    int leftG = (int)worldX / CELL_SIZE;
    int rightG = (int)(worldX + size - 1) / CELL_SIZE;
    int topG = (int)worldY / CELL_SIZE;
    int bottomG = (int)(worldY + size - 1) / CELL_SIZE;

    for (int r = topG; r <= bottomG; r++) {
        for (int c = leftG; c <= rightG; c++) {
            if (r >= 0 && r < GRID_SIZE && c >= 0 && c < GRID_SIZE * MAP_COUNT) {
                // 월드 격자 번호를 기존 [3차원 배열용 맵인덱스]와 [로컬격자]로 쪼갬
                int mapIdx = c / GRID_SIZE;
                int localX = c % GRID_SIZE;

                if (g_mapData[mapIdx][r][localX] > 0) {
                    if (outGridX) *outGridX = c; // 부딪힌 월드 격자 넘김
                    if (outGridY) *outGridY = r;
                    return true;
                }
            }
        }
    }
    return false;
}

void LoadAllImages() {
    for (int i = 0; i < 3; i++) hRealBG[i] = (HBITMAP)LoadImage(NULL, FILE_BACKGROUNDS[i], IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    for (int i = 0; i < 6; i++) hRealTiles[i] = (HBITMAP)LoadImage(NULL, FILE_TILES[i], IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
}