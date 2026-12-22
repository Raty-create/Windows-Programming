#include <windows.h>
#include <math.h>
#include "resource.h"

// 전역 변수
POINT lineStart = { 0, 0 }; // 직선의 시작점 (도형의 중앙)
POINT lineEnd = { 0, 0 };   // 직선의 끝점 (마우스 커서 위치)
BOOL hasLine = FALSE;       // 선이 그려졌는지 여부

int totalSteps = 0;         // 이동에 필요한 총 스텝 수 (프레임)
int currentStep = 0;        // 현재 이동 스텝

int shapeType = IDC_RADIO1; // 도형 모양 (기본: 사각형)
int shapeSize = 15;         // 도형 크기 (기본: Small)
COLORREF shapeColor = RGB(255, 255, 255); // 도형 색상 (기본: 흰색)
BOOL gridOn = FALSE;        // 그리드 활성화 여부

POINT shapePos = { 150, 150 }; // 도형의 현재 위치

BOOL isDrawMode = FALSE; // Draw 버튼 상태
BOOL isDragging = FALSE; // 마우스 드래그 상태
BOOL isMoving = FALSE;   // 도형 이동 상태

int moveSpeed = 20;      // 타이머 간격(ms)

// --- 함수 선언 ---
INT_PTR CALLBACK DlgProc(HWND, UINT, WPARAM, LPARAM);
void UpdateShapeState(HWND hDlg);
void DrawScene(HWND hDlg, HDC hdc);

// 메인 함수
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    DialogBox(hInstance, MAKEINTRESOURCE(IDD_DIALOG1), NULL, DlgProc);
    return 0;
}

// 컨트롤 상태 업데이트
void UpdateShapeState(HWND hDlg) {
    int r = (SendDlgItemMessage(hDlg, IDC_CHECK1, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 255 : 0;
    int g = (SendDlgItemMessage(hDlg, IDC_CHECK2, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 255 : 0;
    int b = (SendDlgItemMessage(hDlg, IDC_CHECK3, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 255 : 0;

    if (r == 0 && g == 0 && b == 0) shapeColor = RGB(255, 255, 255);
    else shapeColor = RGB(r, g, b);

    if (SendDlgItemMessage(hDlg, IDC_RADIO3, BM_GETCHECK, 0, 0) == BST_CHECKED) shapeSize = 15;
    else if (SendDlgItemMessage(hDlg, IDC_RADIO4, BM_GETCHECK, 0, 0) == BST_CHECKED) shapeSize = 30;
    else if (SendDlgItemMessage(hDlg, IDC_RADIO5, BM_GETCHECK, 0, 0) == BST_CHECKED) shapeSize = 45;

    if (SendDlgItemMessage(hDlg, IDC_RADIO1, BM_GETCHECK, 0, 0) == BST_CHECKED) shapeType = IDC_RADIO1;
    else if (SendDlgItemMessage(hDlg, IDC_RADIO2, BM_GETCHECK, 0, 0) == BST_CHECKED) shapeType = IDC_RADIO2;

    gridOn = (SendDlgItemMessage(hDlg, IDC_RADIO6, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

// 화면 그리기
void DrawScene(HWND hDlg, HDC hdc) {
    // 1. 그리드
    if (gridOn) {
        HPEN hGridPen = CreatePen(PS_DOT, 1, RGB(200, 200, 200));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hGridPen);
        RECT rc;
        GetClientRect(hDlg, &rc);
        for (int x = 0; x < rc.right; x += 50) {
            MoveToEx(hdc, x, 0, NULL); LineTo(hdc, x, rc.bottom);
        }
        for (int y = 0; y < rc.bottom; y += 50) {
            MoveToEx(hdc, 0, y, NULL); LineTo(hdc, rc.right, y);
        }
        SelectObject(hdc, hOldPen);
        DeleteObject(hGridPen);
    }

    // 2. 직선 그리기 (배열 대신 시작점과 끝점만 연결)
    if (hasLine) {
        HPEN hPathPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPathPen);
        MoveToEx(hdc, lineStart.x, lineStart.y, NULL);
        LineTo(hdc, lineEnd.x, lineEnd.y);
        SelectObject(hdc, hOldPen);
        DeleteObject(hPathPen);
    }

    // 3. 도형 그리기
    HBRUSH hBrush = CreateSolidBrush(shapeColor);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    if (shapeType == IDC_RADIO1) {
        Rectangle(hdc, shapePos.x - shapeSize, shapePos.y - shapeSize,
            shapePos.x + shapeSize, shapePos.y + shapeSize);
    }
    else if (shapeType == IDC_RADIO2) {
        Ellipse(hdc, shapePos.x - shapeSize, shapePos.y - shapeSize,
            shapePos.x + shapeSize, shapePos.y + shapeSize);
    }

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

// 다이얼로그 프로시저
INT_PTR CALLBACK DlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG:
        CheckRadioButton(hDlg, IDC_RADIO1, IDC_RADIO2, IDC_RADIO1);
        CheckRadioButton(hDlg, IDC_RADIO3, IDC_RADIO5, IDC_RADIO3);
        CheckRadioButton(hDlg, IDC_RADIO6, IDC_RADIO7, IDC_RADIO7);
        UpdateShapeState(hDlg);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);

        if (id >= IDC_RADIO1 && id <= IDC_CHECK3) {
            UpdateShapeState(hDlg);
            InvalidateRect(hDlg, NULL, TRUE);
        }
        else {
            switch (id) {
            case IDC_BUTTON1: // Draw
                isDrawMode = TRUE;
                break;
            case IDC_BUTTON2: // Move
                if (hasLine && !isMoving) {
                    isMoving = TRUE;
                    currentStep = 0;

                    // 피타고라스 정리로 두 점 사이의 거리 계산
                    double dx = lineEnd.x - lineStart.x;
                    double dy = lineEnd.y - lineStart.y;
                    double distance = sqrt(dx * dx + dy * dy);

                    // 거리에 비례하여 이동 스텝 분할 (숫자가 작을수록 부드럽고 촘촘하게 이동)
                    totalSteps = (int)(distance / 2.0);
                    if (totalSteps < 1) totalSteps = 1;

                    SetTimer(hDlg, 1, moveSpeed, NULL);
                }
                break;
            case IDC_BUTTON3: // Speed+ 
                if (moveSpeed > 5) moveSpeed -= 5;
                if (isMoving) {
                    KillTimer(hDlg, 1);
                    SetTimer(hDlg, 1, moveSpeed, NULL);
                }
                break;
            case IDC_BUTTON4: // Speed-
                moveSpeed += 5;
                if (isMoving) {
                    KillTimer(hDlg, 1);
                    SetTimer(hDlg, 1, moveSpeed, NULL);
                }
                break;
            case IDC_BUTTON5: // Quit
                EndDialog(hDlg, 0);
                break;
            }
        }
    }
    break;

    case WM_LBUTTONDOWN:
        if (isDrawMode && !isMoving) {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            RECT rcShape = { shapePos.x - shapeSize, shapePos.y - shapeSize,
                             shapePos.x + shapeSize, shapePos.y + shapeSize };

            if (PtInRect(&rcShape, pt)) {
                isDragging = TRUE;
                hasLine = TRUE;
                lineStart = shapePos; // 시작점 고정
                lineEnd = pt;         // 끝점 초기화
                SetCapture(hDlg);
            }
        }
        break;

    case WM_MOUSEMOVE:
        if (isDragging) {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            lineEnd = pt; // 마우스 이동 시 끝점만 계속 갱신
            InvalidateRect(hDlg, NULL, TRUE);
        }
        break;

    case WM_LBUTTONUP:
        if (isDragging) {
            isDragging = FALSE;
            ReleaseCapture();
        }
        break;

    case WM_TIMER:
        if (wParam == 1 && isMoving) {
            currentStep++;
            if (currentStep <= totalSteps) {
                // 선형 보간(Linear Interpolation)을 통한 정확한 좌표 계산
                shapePos.x = lineStart.x + (lineEnd.x - lineStart.x) * currentStep / totalSteps;
                shapePos.y = lineStart.y + (lineEnd.y - lineStart.y) * currentStep / totalSteps;
                InvalidateRect(hDlg, NULL, TRUE);
            }
            else { // 목표 지점 도달
                KillTimer(hDlg, 1);
                isMoving = FALSE;
                //hasLine = FALSE; // 도착 후 선을 없앰 (유지하고 싶다면 이 줄 삭제)
            }
        }
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hDlg, &ps);
        DrawScene(hDlg, hdc);
        EndPaint(hDlg, &ps);
    }
    break;
    }
    return (INT_PTR)FALSE;
}