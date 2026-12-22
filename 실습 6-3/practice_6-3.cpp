#include <windows.h>
#include <tchar.h>
#include <stdlib.h>

// --- 상 수 및 컨트롤 ID 정 의 ---
#define IDC_EDIT_DISPLAY 1000
#define IDC_BTN_QUIT     2000

// 격자형 버튼 ID 기틀 (행별 오프셋 조합)
#define BTN_ID(row, col) (3000 + (row * 10) + col)

// 전역 변수
HWND hCalcDlg = NULL; // 모덜리스 계산기 대화상자 창 핸들
HWND hEdit = NULL;     // 에디트 박스 핸들
BOOL bBinaryMode = FALSE; // 2진수 모드 활성화 여부
TCHAR szSavedDecimal[512] = _T("0"); // 2진수 변환 전 10진수 문자열 저장용

// 프로토타입 선언
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK CalcDlgProc(HWND, UINT, WPARAM, LPARAM);
double EvaluateExpression(const TCHAR* expr);
void FormatDouble(double val, TCHAR* buf, int bufSize);
void ReverseNumbers(TCHAR* str);
void ToBinaryString(long long num, TCHAR* buf, int bufSize);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASS wndClass;
    HWND hWnd;
    MSG msg;

    // 1. 메인 윈도우 클래스 등록
    wndClass.style = CS_HREDRAW | CS_VREDRAW;
    wndClass.lpfnWndProc = WndProc;
    wndClass.cbClsExtra = 0;
    wndClass.cbWndExtra = 0;
    wndClass.hInstance = hInstance;
    wndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndClass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
    wndClass.lpszMenuName = NULL;
    wndClass.lpszClassName = _T("MainCalculatorApp");

    if (!RegisterClass(&wndClass)) return 0;

    // 2. 모덜리스 대화상자 전역 윈도우 클래스 등록
    WNDCLASS dlgClass = wndClass;
    dlgClass.lpfnWndProc = CalcDlgProc;
    dlgClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    dlgClass.lpszClassName = _T("ModelessCalcDlg");

    if (!RegisterClass(&dlgClass)) return 0;

    // 메인 배경 윈도우 생성
    hWnd = CreateWindow(_T("MainCalculatorApp"), _T("실습 6-3: 계산기 메인 프로그램"),
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 600, 600,
        NULL, NULL, hInstance, NULL);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 모덜리스 대화상자 메시지 루프
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (hCalcDlg == NULL || !IsDialogMessage(hCalcDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}

// 메인 부모 윈도우 프로시저
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE);

    switch (message) {
    case WM_CREATE:
        hCalcDlg = CreateWindowEx(WS_EX_DLGMODALFRAME, _T("ModelessCalcDlg"), _T("Calculator Dialog"),
            WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
            100, 100, 430, 420, hWnd, NULL, hInst, NULL);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

// 모덜리스 대화상자(계산기 본체) 프로시저
LRESULT CALLBACK CalcDlgProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE);

    static LPCTSTR labels[4][6] = {
        { _T("7"), _T("8"), _T("9"), _T("/"), _T("CE"), _T("C") },
        { _T("4"), _T("5"), _T("6"), _T("*"), _T("1/2"), _T("*10") },
        { _T("1"), _T("2"), _T("3"), _T("-"), _T("x²"), _T("R") },
        { _T("0"), _T("."), _T("="), _T("+"), _T("←"), _T("2진수") }
    };

    switch (message) {
    case WM_CREATE:
        hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, _T("EDIT"), _T("0"),
            WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_AUTOHSCROLL,
            20, 20, 375, 35, hWnd, (HMENU)IDC_EDIT_DISPLAY, hInst, NULL);

        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 6; c++) {
                CreateWindow(_T("BUTTON"), labels[r][c], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    20 + (c * 63), 75 + (r * 50), 55, 42,
                    hWnd, (HMENU)(INT_PTR)BTN_ID(r, c), hInst, NULL);
            }
        }

        CreateWindow(_T("BUTTON"), _T("종료하기"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            20, 285, 375, 40, hWnd, (HMENU)IDC_BTN_QUIT, hInst, NULL);
        return 0;

    case WM_COMMAND:
    {
        WORD wmId = LOWORD(wParam);
        TCHAR buf[512] = { 0 };
        GetWindowText(hEdit, buf, 512);
        int len = (int)_tcslen(buf);

        if (wmId == IDC_BTN_QUIT) {
            DestroyWindow(hWnd);
            return 0;
        }

        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 6; c++) {
                if (wmId == BTN_ID(r, c)) {
                    LPCTSTR cmd = labels[r][c];

                    // ★ 해결 포인트 1: 숫자인지 검사하기 전에 특수 명령어(2진수, 1/2 등)를 문자열 비교로 먼저 걸러냅니다.
                    if (_tcscmp(cmd, _T("2진수")) == 0) {
                        if (!bBinaryMode) {
                            // 현재 에디트창의 수식을 먼저 계산한 뒤 2진수로 변환
                            double decimalVal = EvaluateExpression(buf);
                            FormatDouble(decimalVal, szSavedDecimal, 512); // 복원용 10진수 저장

                            TCHAR binBuf[256] = { 0 };
                            ToBinaryString((long long)decimalVal, binBuf, 256);
                            SetWindowText(hEdit, binBuf);
                            bBinaryMode = TRUE;
                        }
                        else {
                            // 이미 2진수 모드라면 다시 눌렀을 때 원래 10진수로 복원
                            SetWindowText(hEdit, szSavedDecimal);
                            bBinaryMode = FALSE;
                        }
                    }
                    else if (_tcscmp(cmd, _T("C")) == 0) {
                        SetWindowText(hEdit, _T("0"));
                        bBinaryMode = FALSE;
                    }
                    else if (_tcscmp(cmd, _T("=")) == 0) {
                        if (!bBinaryMode) {
                            double res = EvaluateExpression(buf);
                            FormatDouble(res, buf, 512);
                            SetWindowText(hEdit, buf);
                        }
                    }
                    else if (_tcscmp(cmd, _T("CE")) == 0) {
                        if (!bBinaryMode && len > 0) {
                            int i = len - 1;
                            if (buf[i] == '+' || buf[i] == '-' || buf[i] == '*' || buf[i] == '/') {
                                buf[i] = '\0';
                            }
                            else {
                                while (i >= 0 && buf[i] != '+' && buf[i] != '-' && buf[i] != '*' && buf[i] != '/') {
                                    i--;
                                }
                                buf[i + 1] = '\0';
                            }
                            if (_tcslen(buf) == 0) _tcscpy_s(buf, 512, _T("0"));
                            SetWindowText(hEdit, buf);
                        }
                    }
                    else if (_tcscmp(cmd, _T("←")) == 0) {
                        if (!bBinaryMode) {
                            if (len > 1) {
                                buf[len - 1] = '\0';
                                SetWindowText(hEdit, buf);
                            }
                            else {
                                SetWindowText(hEdit, _T("0"));
                            }
                        }
                    }
                    else if (_tcscmp(cmd, _T("x²")) == 0) {
                        if (!bBinaryMode) {
                            double val = EvaluateExpression(buf);
                            FormatDouble(val * val, buf, 512);
                            SetWindowText(hEdit, buf);
                        }
                    }
                    else if (_tcscmp(cmd, _T("1/2")) == 0) {
                        if (!bBinaryMode) {
                            double val = EvaluateExpression(buf);
                            FormatDouble(val * 0.5, buf, 512);
                            SetWindowText(hEdit, buf);
                        }
                    }
                    else if (_tcscmp(cmd, _T("*10")) == 0) {
                        if (!bBinaryMode) {
                            double val = EvaluateExpression(buf);
                            FormatDouble(val * 10.0, buf, 512);
                            SetWindowText(hEdit, buf);
                        }
                    }
                    else if (_tcscmp(cmd, _T("R")) == 0) {
                        if (!bBinaryMode) {
                            ReverseNumbers(buf);
                            SetWindowText(hEdit, buf);
                        }
                    }
                    // ★ 해결 포인트 2: 순수 한 자리 숫자이거나 소수점일 때만 숫자로 입력받도록 제한
                    else if (((_tcslen(cmd) == 1 && _istdigit(cmd[0])) || cmd[0] == '.') && !bBinaryMode) {
                        if (_tcscmp(buf, _T("0")) == 0 && cmd[0] != '.') {
                            SetWindowText(hEdit, cmd);
                        }
                        else {
                            _tcscat_s(buf, 512, cmd);
                            SetWindowText(hEdit, buf);
                        }
                    }
                    // 사칙연산 기호 처리
                    else if ((_tcscmp(cmd, _T("+")) == 0 || _tcscmp(cmd, _T("-")) == 0 ||
                        _tcscmp(cmd, _T("*")) == 0 || _tcscmp(cmd, _T("/")) == 0) && !bBinaryMode) {
                        _tcscat_s(buf, 512, cmd);
                        SetWindowText(hEdit, buf);
                    }
                    return 0;
                }
            }
        }
    }
    break;

    case WM_CLOSE:
        hCalcDlg = NULL;
        DestroyWindow(hWnd);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

// --- 유 틸 리 티 함 수 ---

// 사칙연산 수식 파싱 엔진
double EvaluateExpression(const TCHAR* expr) {
    double numbers[100] = { 0 };
    TCHAR ops[100] = { 0 };
    int numCount = 0, opCount = 0;
    int i = 0, len = (int)_tcslen(expr);
    BOOL expectNumber = TRUE;

    while (i < len) {
        if (expr[i] == _T(' ')) { i++; continue; }
        if (expectNumber && (expr[i] == _T('-') || _istdigit(expr[i]) || expr[i] == _T('.'))) {
            TCHAR* endPtr;
            numbers[numCount++] = _tcstod(&expr[i], &endPtr);
            i = (int)(endPtr - expr);
            expectNumber = FALSE;
        }
        else if (expr[i] == _T('+') || expr[i] == _T('-') || expr[i] == _T('*') || expr[i] == _T('/')) {
            ops[opCount++] = expr[i];
            i++;
            expectNumber = TRUE;
        }
        else {
            i++;
        }
    }
    if (numCount == 0) return 0.0;

    double numbers2[100] = { 0 };
    TCHAR ops2[100] = { 0 };
    int numCount2 = 0, opCount2 = 0;

    numbers2[numCount2++] = numbers[0];
    for (int j = 0; j < opCount; j++) {
        TCHAR op = ops[j];
        double nextNum = (j + 1 < numCount) ? numbers[j + 1] : 0.0;
        if (op == _T('*')) {
            numbers2[numCount2 - 1] *= nextNum;
        }
        else if (op == _T('/')) {
            numbers2[numCount2 - 1] = (nextNum != 0.0) ? (numbers2[numCount2 - 1] / nextNum) : 0.0;
        }
        else {
            ops2[opCount2++] = op;
            numbers2[numCount2++] = nextNum;
        }
    }

    double result = numbers2[0];
    for (int j = 0; j < opCount2; j++) {
        if (ops2[j] == _T('+')) result += numbers2[j + 1];
        else if (ops2[j] == _T('-')) result -= numbers2[j + 1];
    }
    return result;
}

void FormatDouble(double val, TCHAR* buf, int bufSize) {
    if (val == (long long)val) _stprintf_s(buf, bufSize, _T("%lld"), (long long)val);
    else _stprintf_s(buf, bufSize, _T("%.6g"), val);
}

void ReverseNumbers(TCHAR* str) {
    int len = (int)_tcslen(str);
    int i = 0;
    while (i < len) {
        if (_istdigit(str[i])) {
            int start = i;
            while (i < len && (_istdigit(str[i]) || str[i] == '.')) { i++; }
            int end = i - 1;
            while (start < end) {
                TCHAR temp = str[start];
                str[start] = str[end];
                str[end] = temp;
                start++; end--;
            }
        }
        else { i++; }
    }
}

// ★ 해결 포인트 3: 최소 4자리를 보장(0010, 0100)하는 이진수 변환 함수
void ToBinaryString(long long num, TCHAR* buf, int bufSize) {
    if (num < 0) num = 0; // 예외 처리 (음수는 0으로 처리)

    TCHAR temp[65] = { 0 };
    int idx = 0;
    unsigned long long u_num = (unsigned long long)num;

    if (u_num == 0) {
        temp[idx++] = _T('0');
    }
    else {
        while (u_num > 0) {
            temp[idx++] = (u_num % 2) ? _T('1') : _T('0');
            u_num /= 2;
        }
    }

    // 최소 4자리가 채워질 때까지 '0'을 덧붙임 (나중에 뒤집으므로 왼쪽에 0이 채워지는 효과)
    while (idx < 4) {
        temp[idx++] = _T('0');
    }

    // 문자열 뒤집어서 최종 버퍼에 복사
    int b_idx = 0;
    for (int i = idx - 1; i >= 0 && b_idx < bufSize - 1; i--) {
        buf[b_idx++] = temp[i];
    }
    buf[b_idx] = _T('\0');
}