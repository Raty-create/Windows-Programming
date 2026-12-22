#include <windows.h>
#include <math.h>
#include "resource.h"

// --- 전역 변수 선언 ---
HWND g_hWnd = NULL;
HWND g_hDlg = NULL;

BOOL bDrawCurve = FALSE;
int curveType = IDC_RADIO1;

int offsetX = 0;
double ampScale = 1.0;      // Y축 진폭 스케일 (1.0 = 원래 폭, 0.0 = 평면)
double ampStep = -0.02;     // 진폭 변화량 (위아래 반복용)
int circleT = 0;

BOOL isMoveX = FALSE;
BOOL isMoveY = FALSE;
BOOL isCircleMove = FALSE;

COLORREF lineColor = RGB(0, 0, 0);

// --- 함수 선언 ---
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK DlgProc(HWND, UINT, WPARAM, LPARAM);
void UpdateColor(HWND hDlg);
void GetCurvePoint(int t, int type, int* x, int* y);
void DrawScene(HDC hdc, HWND hWnd);

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = TEXT("Practice6_2_Class");
    RegisterClass(&wc);

    g_hWnd = CreateWindow(TEXT("Practice6_2_Class"), TEXT("Window Title Name"),
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        NULL, NULL, hInstance, NULL);

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    g_hDlg = CreateDialog(hInstance, MAKEINTRESOURCE(IDD_DIALOG1), g_hWnd, DlgProc);
    ShowWindow(g_hDlg, SW_SHOW);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (!g_hDlg || !IsDialogMessage(g_hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}

// 색상 합성 함수
void UpdateColor(HWND hDlg) {
    BOOL isCyan = (SendDlgItemMessage(hDlg, IDC_CHECK1, BM_GETCHECK, 0, 0) == BST_CHECKED);
    BOOL isMagenta = (SendDlgItemMessage(hDlg, IDC_CHECK2, BM_GETCHECK, 0, 0) == BST_CHECKED);
    BOOL isYellow = (SendDlgItemMessage(hDlg, IDC_CHECK3, BM_GETCHECK, 0, 0) == BST_CHECKED);
    BOOL isInvert = (SendDlgItemMessage(hDlg, IDC_CHECK4, BM_GETCHECK, 0, 0) == BST_CHECKED);

    int r = 0, g = 0, b = 0;

    if (isCyan || isMagenta || isYellow) {
        if (isMagenta || isYellow) r = 255;
        if (isCyan || isYellow) g = 255;
        if (isCyan || isMagenta) b = 255;
    }

    if (isInvert) {
        r = 255 - r; g = 255 - g; b = 255 - b;
    }
    lineColor = RGB(r, g, b);
}

// 매개변수 t에 따른 곡선 좌표 계산 (진폭 적용 전의 기본형태)
void GetCurvePoint(int t, int type, int* x, int* y) {
    *x = t;
    double rad = t * 3.141592 / 180.0;

    switch (type) {
    case IDC_RADIO1: // sin 곡선
        *y = (int)(100.0 * sin(rad * 2.0));
        break;

    case IDC_RADIO2: // Half-circle
    {
        int r = 60;
        int period = r * 4;
        int local_t = (t % period + period) % period;

        if (local_t < 2 * r) {
            int dx = local_t - r;
            double inner = r * r - dx * dx;
            if (inner < 0) inner = 0;
            *y = (int)sqrt(inner);
        }
        else {
            int dx = local_t - 3 * r;
            double inner = r * r - dx * dx;
            if (inner < 0) inner = 0;
            *y = -(int)sqrt(inner);
        }
    }
    break;

    case IDC_RADIO3: // spring 곡선
        *x = (int)(t + 30.0 * cos(rad * 4.0));
        *y = (int)(50.0 * sin(rad * 4.0));
        break;

    case IDC_RADIO4: // Stair-way
    {
        int period = 120;
        int local_t = (t % period + period) % period;

        if (local_t < period / 2) {
            *y = 80;
        }
        else {
            *y = -80;
        }
    }
    break;
    }
}

// 화면 그리기 함수 (메인 윈도우에 출력)
void DrawScene(HDC hdc, HWND hWnd) {
    RECT rc;
    GetClientRect(hWnd, &rc);

    int centerX = rc.right / 2;
    int centerY = rc.bottom / 2;

    // 1. 디폴트 십자선 (X/Y축)
    HPEN hAxisPen = CreatePen(PS_SOLID, 1, RGB(150, 150, 150));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hAxisPen);
    MoveToEx(hdc, 0, centerY, NULL); LineTo(hdc, rc.right, centerY);
    MoveToEx(hdc, centerX, 0, NULL); LineTo(hdc, centerX, rc.bottom);
    SelectObject(hdc, hOldPen);
    DeleteObject(hAxisPen);

    if (!bDrawCurve) return;

    // 2. 곡선 그리기
    HPEN hCurvePen = CreatePen(PS_SOLID, 2, lineColor);
    hOldPen = (HPEN)SelectObject(hdc, hCurvePen);

    int margin = 100;

    for (int t = -centerX - margin; t < centerX + margin; t++) {
        int actualT = t - offsetX;

        int cx, cy;
        GetCurvePoint(actualT, curveType, &cx, &cy);

        int drawX = centerX + cx + offsetX;
        // cy(기본 높이)에 ampScale(진폭 비율)을 곱해서 X축으로 수렴/확장시킴
        int drawY = centerY - (int)(cy * ampScale);

        if (t == -centerX - margin) MoveToEx(hdc, drawX, drawY, NULL);
        else LineTo(hdc, drawX, drawY);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hCurvePen);

    // 3. 원 이동 및 텍스트
    if (isCircleMove || circleT > 0) {
        int baseT = -centerX + circleT;
        if (baseT > centerX) {
            circleT = 0; baseT = -centerX;
        }

        int actualT = baseT - offsetX;
        int cx, cy;
        GetCurvePoint(actualT, curveType, &cx, &cy);

        int drawX = centerX + cx + offsetX;
        // 원의 Y좌표에도 똑같이 진폭 비율을 적용하여 궤적에 정확히 붙어있게 함
        int drawY = centerY - (int)(cy * ampScale);

        HBRUSH hBrush = CreateSolidBrush(RGB(255, 100, 100));
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
        Ellipse(hdc, drawX - 15, drawY - 15, drawX + 15, drawY + 15);
        SelectObject(hdc, hOldBrush);
        DeleteObject(hBrush);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0));
        TextOut(hdc, drawX - 30, drawY - 35, TEXT("It's moving"), 11);
    }
}

// 메인 윈도우 프로시저
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_TIMER:
        if (wParam == 1) { // Move_x
            offsetX += 5;
            InvalidateRect(hWnd, NULL, TRUE);
        }
        else if (wParam == 2) { // Move_y (진폭 줄어들기/늘어나기 애니메이션)
            ampScale += ampStep;

            // 폭이 0 이하가 되면 다시 늘어나도록 방향 전환
            if (ampScale <= 0.0) {
                ampScale = 0.0;
                ampStep = 0.02; // 증가 방향
            }
            // 원래 폭(1.0)에 도달하면 다시 줄어들도록 방향 전환
            else if (ampScale >= 1.0) {
                ampScale = 1.0;
                ampStep = -0.02; // 감소 방향
            }
            InvalidateRect(hWnd, NULL, TRUE);
        }
        else if (wParam == 3) { // 원이동
            circleT += 10;
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        DrawScene(hdc, hWnd);
        EndPaint(hWnd, &ps);
    }
    break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// 모덜리스 대화상자 프로시저
INT_PTR CALLBACK DlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG:
        SendDlgItemMessage(hDlg, IDC_RADIO1, BM_SETCHECK, BST_UNCHECKED, 0);
        SendDlgItemMessage(hDlg, IDC_RADIO2, BM_SETCHECK, BST_UNCHECKED, 0);
        SendDlgItemMessage(hDlg, IDC_RADIO3, BM_SETCHECK, BST_UNCHECKED, 0);
        SendDlgItemMessage(hDlg, IDC_RADIO4, BM_SETCHECK, BST_UNCHECKED, 0);
        bDrawCurve = FALSE;
        UpdateColor(hDlg);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);

        if (id >= IDC_RADIO1 && id <= IDC_RADIO4) {
            curveType = id;
            bDrawCurve = TRUE;
            offsetX = 0;
            ampScale = 1.0; // 다른 곡선 선택 시 진폭 원래대로 리셋
            ampStep = -0.02;
            circleT = 0;
            InvalidateRect(g_hWnd, NULL, TRUE);
        }
        else if (id >= IDC_CHECK1 && id <= IDC_CHECK4) {
            UpdateColor(hDlg);
            InvalidateRect(g_hWnd, NULL, TRUE);
        }
        else {
            switch (id) {
            case IDC_BUTTON1: // Stop
                if (isMoveX) { KillTimer(g_hWnd, 1); isMoveX = FALSE; }
                if (isMoveY) { KillTimer(g_hWnd, 2); isMoveY = FALSE; }
                if (isCircleMove) { KillTimer(g_hWnd, 3); isCircleMove = FALSE; }
                break;
            case IDC_BUTTON2: // Move_x
                isMoveX = TRUE;
                SetTimer(g_hWnd, 1, 30, NULL);
                break;
            case IDC_BUTTON3: // Move_y
                isMoveY = TRUE;
                SetTimer(g_hWnd, 2, 30, NULL);
                break;
            case IDC_BUTTON4: // Reset
            case IDOK:
                if (isMoveX) KillTimer(g_hWnd, 1);
                if (isMoveY) KillTimer(g_hWnd, 2);
                if (isCircleMove) KillTimer(g_hWnd, 3);
                isMoveX = isMoveY = isCircleMove = FALSE;

                offsetX = 0;
                ampScale = 1.0;  // 리셋 시 진폭 원상복구
                ampStep = -0.02;
                circleT = 0;
                bDrawCurve = FALSE;

                SendDlgItemMessage(hDlg, IDC_RADIO1, BM_SETCHECK, BST_UNCHECKED, 0);
                SendDlgItemMessage(hDlg, IDC_RADIO2, BM_SETCHECK, BST_UNCHECKED, 0);
                SendDlgItemMessage(hDlg, IDC_RADIO3, BM_SETCHECK, BST_UNCHECKED, 0);
                SendDlgItemMessage(hDlg, IDC_RADIO4, BM_SETCHECK, BST_UNCHECKED, 0);

                SendDlgItemMessage(hDlg, IDC_CHECK1, BM_SETCHECK, BST_UNCHECKED, 0);
                SendDlgItemMessage(hDlg, IDC_CHECK2, BM_SETCHECK, BST_UNCHECKED, 0);
                SendDlgItemMessage(hDlg, IDC_CHECK3, BM_SETCHECK, BST_UNCHECKED, 0);
                SendDlgItemMessage(hDlg, IDC_CHECK4, BM_SETCHECK, BST_UNCHECKED, 0);

                UpdateColor(hDlg);
                InvalidateRect(g_hWnd, NULL, TRUE);
                break;
            case IDC_BUTTON5: // 원이동
                isCircleMove = TRUE;
                circleT = 0;
                SetTimer(g_hWnd, 3, 30, NULL);
                break;
            case IDCANCEL:    // 종료
                DestroyWindow(g_hWnd);
                break;
            }
        }
    }
    break;
    }
    return (INT_PTR)FALSE;
}