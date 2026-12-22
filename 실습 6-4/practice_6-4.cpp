#include <windows.h>
#include <tchar.h>

// --- 상 수 설 정 ---
#define GRID_ROWS    50          // 격자 행 개수
#define GRID_COLS    50          // 격자 열 개수
#define CELL_SIZE    10          // 격자 한 칸의 크기 (픽셀)
#define BOARD_X      20          // 보드판 시작 X 좌표
#define BOARD_Y      20          // 보드판 시작 Y 좌표

// 컨트롤 ID 정의
#define IDC_BTN_DRAW    101
#define IDC_BTN_CLEAR   102
#define IDC_BTN_QUIT    103
#define IDC_RAD_RED     201
#define IDC_RAD_GREEN   202
#define IDC_RAD_BLUE    203
#define IDC_RAD_CYAN    204
#define IDC_RAD_YELLOW  205
#define IDC_RAD_MAGENTA 206

// --- 전 역 변 수 ---
BOOL bDrawMode = FALSE;          // 그리기 모드 활성화 여부
BOOL bIsDrawing = FALSE;         // 마우스 드래그 중인지 여부
COLORREF current_color = RGB(255, 0, 0); // 현재 선택된 색상 (기본값: Red)
COLORREF grid[GRID_ROWS][GRID_COLS];     // 격자 색상 저장 배열

// GDI 오브젝트 관련 변수
HBRUSH hWhiteBrush = NULL;
HBRUSH hBgBrush = NULL;

// LRESULT CALLBACK 윈도우 프로시저 선언
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASS wndClass;
    HWND hWnd;
    MSG msg;

    // 배경색을 실습 화면과 유사한 어두운 회색으로 설정
    hBgBrush = CreateSolidBrush(RGB(128, 128, 128));
    hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));

    wndClass.style = CS_HREDRAW | CS_VREDRAW;
    wndClass.lpfnWndProc = WndProc;
    wndClass.cbClsExtra = 0;
    wndClass.cbWndExtra = 0;
    wndClass.hInstance = hInstance;
    wndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndClass.hbrBackground = hBgBrush;
    wndClass.lpszMenuName = NULL;
    wndClass.lpszClassName = _T("PaintBoardClass");

    if (!RegisterClass(&wndClass)) return 0;

    // 윈도우 크기를 보드판과 우측 판넬이 모두 넉넉히 들어가도록 설정 (800x580)
    hWnd = CreateWindow(_T("PaintBoardClass"), _T("실습 6-4: 컨트롤을 사용한 그림판"),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 580,
        NULL, NULL, hInstance, NULL);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 프로그램 종료 시 GDI 자원 해제
    DeleteObject(hBgBrush);
    DeleteObject(hWhiteBrush);

    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE);

    switch (message) {
    case WM_CREATE:
        // 1. 격자 배열 초기화 (모두 흰색으로 설정)
        for (int r = 0; r < GRID_ROWS; r++) {
            for (int c = 0; c < GRID_COLS; c++) {
                grid[r][c] = RGB(255, 255, 255);
            }
        }

        // 2. 우측 컨트롤 판넬 요소 생성 (위치 및 크기 조정)
        // 기능 버튼 3개 생성
        CreateWindow(_T("BUTTON"), _T("그리기"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            570, 60, 130, 35, hWnd, (HMENU)IDC_BTN_DRAW, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("모두 지우기"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            570, 110, 130, 35, hWnd, (HMENU)IDC_BTN_CLEAR, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("종료하기"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            570, 160, 130, 35, hWnd, (HMENU)IDC_BTN_QUIT, hInst, NULL);

        // 색상 선택 그룹박스 생성
        CreateWindow(_T("BUTTON"), _T("Color"), WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            550, 220, 170, 250, hWnd, (HMENU)-1, hInst, NULL);

        // 라디오 버튼 6개 생성 (첫 번째 버튼에 WS_GROUP을 주어 그룹화 시작)
        CreateWindow(_T("BUTTON"), _T("Red"), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
            570, 250, 120, 25, hWnd, (HMENU)IDC_RAD_RED, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("Green"), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            570, 280, 120, 25, hWnd, (HMENU)IDC_RAD_GREEN, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("Blue"), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            570, 310, 120, 25, hWnd, (HMENU)IDC_RAD_BLUE, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("Cyan"), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            570, 340, 120, 25, hWnd, (HMENU)IDC_RAD_CYAN, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("Yellow"), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            570, 370, 120, 25, hWnd, (HMENU)IDC_RAD_YELLOW, hInst, NULL);
        CreateWindow(_T("BUTTON"), _T("Magenta"), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            570, 400, 120, 25, hWnd, (HMENU)IDC_RAD_MAGENTA, hInst, NULL);

        // 최초에 'Red' 라디오 버튼이 선택되어 있도록 설정
        CheckDlgButton(hWnd, IDC_RAD_RED, BST_CHECKED);
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BTN_DRAW:
            bDrawMode = TRUE; // 그리기 기능 활성화
            MessageBox(hWnd, _T("그리기 모드가 활성화되었습니다. 보드판을 드래그하세요."), _T("알림"), MB_OK | MB_ICONINFORMATION);
            break;

        case IDC_BTN_CLEAR:
            // 모든 보드판 칸을 다시 흰색으로 초기화
            for (int r = 0; r < GRID_ROWS; r++) {
                for (int c = 0; c < GRID_COLS; c++) {
                    grid[r][c] = RGB(255, 255, 255);
                }
            }
            // 보드판 영역만 다시 그리기 요청
            RECT rcBoard;
            rcBoard.left = BOARD_X;
            rcBoard.top = BOARD_Y;
            rcBoard.right = BOARD_X + (GRID_COLS * CELL_SIZE);
            rcBoard.bottom = BOARD_Y + (GRID_ROWS * CELL_SIZE);
            InvalidateRect(hWnd, &rcBoard, TRUE);
            break;

        case IDC_BTN_QUIT:
            SendMessage(hWnd, WM_CLOSE, 0, 0);
            break;

            // 라디오 버튼 선택에 따른 색상값 매핑
        case IDC_RAD_RED:     current_color = RGB(255, 0, 0);     break;
        case IDC_RAD_GREEN:   current_color = RGB(0, 255, 0);     break;
        case IDC_RAD_BLUE:    current_color = RGB(0, 0, 255);     break;
        case IDC_RAD_CYAN:    current_color = RGB(0, 255, 255);   break;
        case IDC_RAD_YELLOW:  current_color = RGB(255, 255, 0);   break;
        case IDC_RAD_MAGENTA: current_color = RGB(255, 0, 255);   break;
        }
        return 0;

        // 우측 흰색 판넬 위에 올려진 라디오 버튼/그룹박스의 배경을 투명/흰색으로 처리
    case WM_CTLCOLORSTATIC:
    {
        HDC hdcStatic = (HDC)wParam;
        SetBkColor(hdcStatic, RGB(255, 255, 255));
        return (INT_PTR)hWhiteBrush;
    }

    case WM_LBUTTONDOWN:
        if (bDrawMode) {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);

            // 마우스 클릭 위치가 보드판 영역 내부인지 확인
            if (x >= BOARD_X && x < BOARD_X + (GRID_COLS * CELL_SIZE) &&
                y >= BOARD_Y && y < BOARD_Y + (GRID_ROWS * CELL_SIZE)) {
                bIsDrawing = TRUE;

                int c = (x - BOARD_X) / CELL_SIZE;
                int r = (y - BOARD_Y) / CELL_SIZE;

                if (grid[r][c] != current_color) {
                    grid[r][c] = current_color;

                    // 변경된 해당 셀(Cell)의 사각형 영역만 갱신요청하여 성능 최적화
                    RECT rcCell = { BOARD_X + c * CELL_SIZE, BOARD_Y + r * CELL_SIZE,
                                    BOARD_X + (c + 1) * CELL_SIZE, BOARD_Y + (r + 1) * CELL_SIZE };
                    InvalidateRect(hWnd, &rcCell, FALSE);
                }
            }
        }
        return 0;

    case WM_MOUSEMOVE:
        // 그리기 모드이고, 왼쪽 마우스 버튼이 눌린 상태에서 드래그 중일 때
        if (bDrawMode && bIsDrawing && (wParam & MK_LBUTTON)) {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);

            if (x >= BOARD_X && x < BOARD_X + (GRID_COLS * CELL_SIZE) &&
                y >= BOARD_Y && y < BOARD_Y + (GRID_ROWS * CELL_SIZE)) {

                int c = (x - BOARD_X) / CELL_SIZE;
                int r = (y - BOARD_Y) / CELL_SIZE;

                // 불필요한 중복 렌더링을 방지하기 위해 색상이 바뀔 때만 처리
                if (grid[r][c] != current_color) {
                    grid[r][c] = current_color;

                    RECT rcCell = { BOARD_X + c * CELL_SIZE, BOARD_Y + r * CELL_SIZE,
                                    BOARD_X + (c + 1) * CELL_SIZE, BOARD_Y + (r + 1) * CELL_SIZE };
                    InvalidateRect(hWnd, &rcCell, FALSE);
                }
            }
        }
        return 0;

    case WM_LBUTTONUP:
        bIsDrawing = FALSE;
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        // 1. 우측 대화상자(Dialog Box) 형태의 판넬 배경 그리기
        RECT rcPanel = { 530, 20, 750, 510 };
        FillRect(hdc, &rcPanel, hWhiteBrush);

        // 판넬 상단 테두리선 및 Dialog 텍스트 추가로 교재 UI 묘사
        SetBkColor(hdc, RGB(255, 255, 255));
        TextOut(hdc, 540, 30, _T("Dialog"), 6);

        // 2. 좌측 격자 보드판 및 채워진 셀 그리기
        HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0)); // 검은색 격자 선
        HPEN hOldPen = (HPEN)SelectObject(hdc, hGridPen);

        for (int r = 0; r < GRID_ROWS; r++) {
            for (int c = 0; c < GRID_COLS; c++) {
                RECT rcCell;
                rcCell.left = BOARD_X + c * CELL_SIZE;
                rcCell.top = BOARD_Y + r * CELL_SIZE;
                rcCell.right = rcCell.left + CELL_SIZE;
                rcCell.bottom = rcCell.top + CELL_SIZE;

                // 화면에 무조건 다 그리는 것이 아니라, 무효화(Invalidate)된 영역과 겹치는 셀만 선별하여 그리기 수행
                RECT rcDummy;
                if (IntersectRect(&rcDummy, &ps.rcPaint, &rcCell)) {
                    HBRUSH hCellBrush = CreateSolidBrush(grid[r][c]);
                    FillRect(hdc, &rcCell, hCellBrush);
                    DeleteObject(hCellBrush);

                    // 격자 테두리선 렌더링
                    MoveToEx(hdc, rcCell.left, rcCell.top, NULL);
                    LineTo(hdc, rcCell.right, rcCell.top);
                    LineTo(hdc, rcCell.right, rcCell.bottom);
                    LineTo(hdc, rcCell.left, rcCell.bottom);
                    LineTo(hdc, rcCell.left, rcCell.top);
                }
            }
        }

        SelectObject(hdc, hOldPen);
        DeleteObject(hGridPen);

        EndPaint(hWnd, &ps);
    }
    return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}