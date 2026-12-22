#include <windows.h>
#include <tchar.h>
#include <stdio.h>

// --- 컨트롤 및 타이머 ID 정의 ---
#define IDC_CHILD_WIN     100
#define IDC_LISTBOX       101
#define IDC_BTN_SELECT    102
#define IDC_BTN_MOVE      103
#define IDC_BTN_STOP      104
#define IDC_BTN_COMPLETE  105
#define IDC_BTN_LEFT      106
#define IDC_BTN_RIGHT     107
#define IDC_EDIT_STATUS   108
#define TIMER_MOVE        1

// --- [사용자 설정] 이미지 파일 경로 설정 배열 ---
const wchar_t* IMAGE_FILES[10] = {
    L"세모.bmp",  // 1번째 이미지 파일명
    L"네모.bmp",  // 2번째 이미지 파일명
    L"마름모.bmp",  // 3번째 이미지 파일명
    L"원.bmp",  // 4번째 이미지 파일명
    L"화살표.bmp",  // 5번째 이미지 파일명
    L"표창.bmp",  // 6번째 이미지 파일명
    L"말풍선.bmp",  // 7번째 이미지 파일명
    L"이건 뭘까.bmp",  // 8번째 이미지 파일명
    L"이것은 피카츄일까.bmp",  // 9번째 이미지 파일명
    L"사랑은 깨지는 거야.bmp"   // 10번째 이미지 파일명
};

// --- 전역 변수 선언 ---
HWND hMainWnd = NULL;
HWND hChildWnd = NULL;
HWND hListBox = NULL;
HWND hEditStatus = NULL;

HBITMAP hBitmaps[10] = { NULL }; // 로드된 비트맵 핸들 저장
int chainedImages[10];          // 연결된 이미지들의 인덱스 저장 배열
int chainCount = 0;             // 현재까지 연결된 이미지 개수
int xOffset = 0;                // 좌측 차일드 윈도우의 스크롤 오프셋 변수
BOOL isMoving = FALSE;          // 자동 이동(애니메이션) 상태 플래그

// 크기 상수 정의 (교재 이미지 레이아웃 기준)
const int IMG_WIDTH = 600;
const int IMG_HEIGHT = 450;

// --- 프로토타입 선언 ---
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ChildWndProc(HWND, UINT, WPARAM, LPARAM);
void UpdateStatusEdit();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSW wndClass;
    HWND hWnd;
    MSG msg;

    // 1. 메인 부모 윈도우 클래스 등록
    wndClass.style = CS_HREDRAW | CS_VREDRAW;
    wndClass.lpfnWndProc = WndProc;
    wndClass.cbClsExtra = 0;
    wndClass.cbWndExtra = 0;
    wndClass.hInstance = hInstance;
    wndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndClass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
    wndClass.lpszMenuName = NULL;
    wndClass.lpszClassName = L"MainConnectedImageApp";

    if (!RegisterClassW(&wndClass)) return 0;

    // 2. 그림이 그려질 좌측 차일드 윈도우 클래스 등록
    WNDCLASSW childClass = wndClass;
    childClass.lpfnWndProc = ChildWndProc;
    childClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH); // 빈 칸은 하얗게 표현됨
    childClass.lpszClassName = L"ChildImageCanvasClass";

    if (!RegisterClassW(&childClass)) return 0;

    // 메인 부모 윈도우 생성
    hWnd = CreateWindowW(L"MainConnectedImageApp", L"실습 7-1: 연결된 그림 만들기",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1020, 700,
        NULL, NULL, hInstance, NULL);

    hMainWnd = hWnd;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

// 메인 부모 윈도우 프로시저
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE);
    int i;

    switch (message) {
    case WM_CREATE:
        // 이미지 배열 초기화 및 자동 상태 점검 디버깅 팝업 포함
        for (i = 0; i < 10; i++) {
            chainedImages[i] = -1;
            hBitmaps[i] = (HBITMAP)LoadImageW(NULL, IMAGE_FILES[i], IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

            if (hBitmaps[i] == NULL) {
                wchar_t errorBuf[256];
                swprintf_s(errorBuf, 256, L"이미지를 찾을 수 없습니다:\n%s\n\n프로젝트 폴더 내에 BMP 파일이 있는지 확인하세요.", IMAGE_FILES[i]);
                MessageBoxW(hWnd, errorBuf, L"이미지 로드 실패", MB_OK | MB_ICONERROR);
            }
        }

        // 1. 에디트 박스 생성
        hEditStatus = CreateWindowW(L"EDIT", L"1번째 / 연결 없음",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_CENTER | ES_READONLY,
            250, 20, 200, 30, hWnd, (HMENU)IDC_EDIT_STATUS, hInst, NULL);

        // 2. 좌측 차일드 윈도우 캔버스 생성
        hChildWnd = CreateWindowW(L"ChildImageCanvasClass", NULL,
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_CLIPCHILDREN,
            50, 80, IMG_WIDTH, IMG_HEIGHT, hWnd, (HMENU)IDC_CHILD_WIN, hInst, NULL);

        // 3. 차일드 윈도우 좌/우 화살표 버튼 생성
        CreateWindowW(L"BUTTON", L"←", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 280, 35, 50, hWnd, (HMENU)IDC_BTN_LEFT, hInst, NULL);
        CreateWindowW(L"BUTTON", L"→", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            655, 280, 35, 50, hWnd, (HMENU)IDC_BTN_RIGHT, hInst, NULL);

        // 4. 우측 리스트 박스 생성
        hListBox = CreateWindowW(L"LISTBOX", NULL,
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
            720, 80, 230, 250, hWnd, (HMENU)IDC_LISTBOX, hInst, NULL);

        for (i = 1; i <= 10; i++) {
            wchar_t itemText[32];
            swprintf_s(itemText, 32, L"Image%02d", i);
            SendMessageW(hListBox, LB_ADDSTRING, 0, (LPARAM)itemText);
        }
        SendMessageW(hListBox, LB_SETCURSEL, 0, 0);

        // 5. 우측 하단 제어 버튼 컴포넌트 생성
        CreateWindowW(L"BUTTON", L"선택 (Select)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            720, 350, 230, 45, hWnd, (HMENU)IDC_BTN_SELECT, hInst, NULL);
        CreateWindowW(L"BUTTON", L"이동 (Move)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            720, 405, 230, 45, hWnd, (HMENU)IDC_BTN_MOVE, hInst, NULL);
        CreateWindowW(L"BUTTON", L"멈춤 (Stop)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            720, 460, 230, 45, hWnd, (HMENU)IDC_BTN_STOP, hInst, NULL);
        CreateWindowW(L"BUTTON", L"완성 (Complete)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            720, 515, 230, 45, hWnd, (HMENU)IDC_BTN_COMPLETE, hInst, NULL);

        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BTN_SELECT:
            if (chainCount < 10) {
                int selIdx = (int)SendMessageW(hListBox, LB_GETCURSEL, 0, 0);
                if (selIdx != LB_ERR) {
                    chainedImages[chainCount] = selIdx;
                    chainCount++;

                    UpdateStatusEdit();
                    InvalidateRect(hChildWnd, NULL, TRUE);
                }
            }
            else {
                MessageBoxW(hWnd, L"최대 10개까지만 연결할 수 있습니다.", L"알림", MB_OK | MB_ICONWARNING);
            }
            break;

        case IDC_BTN_MOVE:
            if (!isMoving && chainCount > 0) {
                SetTimer(hWnd, TIMER_MOVE, 30, NULL);
                isMoving = TRUE;
            }
            break;

        case IDC_BTN_STOP:
            if (isMoving) {
                KillTimer(hWnd, TIMER_MOVE);
                isMoving = FALSE;

                int curIdx = (-xOffset + (IMG_WIDTH / 2)) / IMG_WIDTH;
                xOffset = -(curIdx * IMG_WIDTH);
                UpdateStatusEdit();
                InvalidateRect(hChildWnd, NULL, TRUE);
            }
            break;

        case IDC_BTN_COMPLETE:
            KillTimer(hWnd, TIMER_MOVE);
            isMoving = FALSE;
            MessageBoxW(hWnd, L"이미지 연결 작업이 완료되었습니다!", L"완성", MB_OK | MB_ICONINFORMATION);
            break;

            // ★ 변경 포인트 1: chainCount와 무관하게 10개 슬롯(0~9)을 자유롭게 무조건 이동
        case IDC_BTN_LEFT: // [←] 버튼: 이전 칸으로 이동
        {
            int curIdx = (-xOffset + (IMG_WIDTH / 2)) / IMG_WIDTH;
            curIdx--;

            if (curIdx < 0) curIdx = 0; // 1번째 페이지 고정

            xOffset = -(curIdx * IMG_WIDTH);
            UpdateStatusEdit();
            InvalidateRect(hChildWnd, NULL, TRUE);
        }
        break;

        case IDC_BTN_RIGHT: // [→] 버튼: 다음 칸으로 이동
        {
            int curIdx = (-xOffset + (IMG_WIDTH / 2)) / IMG_WIDTH;
            curIdx++;

            if (curIdx >= 10) curIdx = 9; // 최대 10번째 페이지 고정 (빈 공간이라도 이동 가능)

            xOffset = -(curIdx * IMG_WIDTH);
            UpdateStatusEdit();
            InvalidateRect(hChildWnd, NULL, TRUE);
        }
        break;
        }
        return 0;

    case WM_TIMER:
        if (wParam == TIMER_MOVE) {
            xOffset -= 5;
            // 자동 재생 애니메이션도 최대 10페이지 분량을 기준으로 순환하도록 유연하게 변경
            int maxScroll = -((10 - 1) * IMG_WIDTH);
            if (xOffset < maxScroll - 60) {
                xOffset = 0;
            }
            UpdateStatusEdit();
            InvalidateRect(hChildWnd, NULL, TRUE);
        }
        return 0;

    case WM_DESTROY:
        for (i = 0; i < 10; i++) {
            if (hBitmaps[i] != NULL) DeleteObject(hBitmaps[i]);
        }
        KillTimer(hWnd, TIMER_MOVE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, message, wParam, lParam);
}

// 좌측 그림 전용 차일드 윈도우 프로시저
LRESULT CALLBACK ChildWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        HDC hMemDC = CreateCompatibleDC(hdc);
        int i;

        // 등록된 이미지 개수만큼만 그림판에 그리며, 등록되지 않은 빈 칸은 기본 배경색(흰색) 유지
        for (i = 0; i < chainCount; i++) {
            int imgIdx = chainedImages[i];
            if (hBitmaps[imgIdx] != NULL) {
                SelectObject(hMemDC, hBitmaps[imgIdx]);
                int drawX = (i * IMG_WIDTH) + xOffset;

                BITMAP bmp;
                GetObject(hBitmaps[imgIdx], sizeof(BITMAP), &bmp);

                StretchBlt(hdc, drawX, 0, IMG_WIDTH, IMG_HEIGHT,
                    hMemDC, 0, 0, bmp.bmWidth, bmp.bmHeight, SRCCOPY);
            }
        }
        DeleteDC(hMemDC);
        EndPaint(hWnd, &ps);
    }
    return 0;
    }
    return DefWindowProcW(hWnd, message, wParam, lParam);
}

// ★ 변경 포인트 2: 현재 위치에 이미지가 없어도 화면 상태 번호를 유연하게 조립하는 상태창 함수
void UpdateStatusEdit() {
    int currentVisibleIdx = (-xOffset + (IMG_WIDTH / 2)) / IMG_WIDTH;
    if (currentVisibleIdx >= 10) currentVisibleIdx = 9;
    if (currentVisibleIdx < 0) currentVisibleIdx = 0;

    wchar_t statusBuf[64];

    // 현재 보고 있는 인덱스가 실제로 등록된 이미지 개수 범위 내에 있다면 파일명 표시
    if (currentVisibleIdx < chainCount) {
        int actualImgIdx = chainedImages[currentVisibleIdx];
        swprintf_s(statusBuf, 64, L"%d번째 / Image%02d", currentVisibleIdx + 1, actualImgIdx + 1);
    }
    // 이미지가 등록되지 않은 빈 칸 영역이라면 '연결 없음'으로 우아하게 표시
    else {
        swprintf_s(statusBuf, 64, L"%d번째 / 연결 없음", currentVisibleIdx + 1);
    }

    SetWindowTextW(hEditStatus, statusBuf);
}