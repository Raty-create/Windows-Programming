#include <windows.h>
#include <tchar.h>
#include <stdlib.h>
#include <time.h>

#define MAX_PASTE       5
#define MAX_DBL         10

#define TIMER_BOUNCE    1
#define TIMER_SIZING    2
#define TIMER_ZOOM      3
#define TIMER_INTERVAL  16

#define BOUNCE_STEP     6
#define SIZING_STEP     4
#define SIZING_MAX      150
#define ZOOM_STEP_F     0.02f
#define ZOOM_MAX        3.0f
#define ZOOM_MIN        0.5f
#define EDGE_MARGIN     12
#define ARROW_STEP      10

typedef enum {
    DRAG_NONE,
    DRAG_NEW,
    DRAG_MOVE,
    DRAG_RESIZE_X,
    DRAG_RESIZE_Y,
    DRAG_RESIZE_XY
} DragMode;

typedef struct {
    RECT rect;
    BOOL hFlip;
    BOOL vFlip;
} PasteItem;

typedef struct {
    RECT rect;
} DblItem;

// 윈도우
HWND      g_hWnd;
HINSTANCE g_hInst;

// 이미지
HBITMAP   g_hBmp[2];
HDC       g_hMemDC[2];         // 미리 생성해 두는 메모리 DC
BITMAP    g_bmpInfo[2];
int       g_curImg = 0;

// 돋보기
BOOL      g_hasLens = FALSE;
RECT      g_lensRect;
float     g_zoom = 1.0f;
BOOL      g_invertMode = FALSE;

// 드래그
DragMode  g_dragMode = DRAG_NONE;
POINT     g_ptDown;
RECT      g_lensRectOld;
POINT     g_rubberEnd;
BOOL      g_rubberVisible = FALSE;

// 복사/붙여넣기
HBITMAP   g_hCopied = NULL;
HDC       g_hCopiedDC = NULL;
int       g_copiedW = 0;
int       g_copiedH = 0;
PasteItem g_pasteItems[MAX_PASTE];
int       g_pasteCount = 0;
BOOL      g_fullPaste = FALSE;

// 더블클릭 복사
DblItem   g_dblItems[MAX_DBL];
int       g_dblCount = 0;

// 애니메이션
BOOL      g_bouncing = FALSE;
int       g_bounceDx = BOUNCE_STEP;
int       g_bounceDy = BOUNCE_STEP;
BOOL      g_sizing = FALSE;
int       g_sizingDir = 1;
RECT      g_lensRectBase;
int       g_sizingOffset = 0;
BOOL      g_zooming = FALSE;
int       g_zoomDir = 1;

// 전방 선언

// 초기화
void InitApp(HWND hWnd);
void LoadImages(HWND hWnd);
void FreeImages();
void FreeCopied();

// 렌더링
void DrawScene(HDC hDC, HWND hWnd);
void DrawBackground(HDC hDC, HWND hWnd);
void DrawFullPaste(HDC hDC, HWND hWnd);
void DrawPasteItems(HDC hDC);
void DrawDblItems(HDC hDC, HWND hWnd);
void DrawLens(HDC hDC, HWND hWnd);
void DrawBitmapEx(HDC dstDC,
    int dx, int dy, int dw, int dh,
    HDC srcDC,
    int sx, int sy, int sw, int sh,
    BOOL hFlip, BOOL vFlip, BOOL invert);

// 고무줄
void DrawRubberRect(HWND hWnd, RECT r);

// 돋보기 헬퍼
DragMode GetDragMode(POINT pt);
void     MoveLens(int dx, int dy);
void     ClampLens();

// 복사/붙여넣기
void CopyLens(HWND hWnd);
void AddPasteItem(HWND hWnd);
void FlipH();
void FlipV();

// 리셋
void ResetAll(HWND hWnd);

// 입력
void HandleKey(HWND hWnd, int key);
void HandleLButtonDown(HWND hWnd, int x, int y);
void HandleMouseMove(HWND hWnd, int x, int y);
void HandleLButtonUp(HWND hWnd, int x, int y);
void HandleLButtonDblClk(HWND hWnd, int x, int y);

// 애니메이션
void StartBounce(HWND hWnd);
void StopBounce(HWND hWnd);
void StartSizing(HWND hWnd);
void StopSizing(HWND hWnd);
void StartZoom(HWND hWnd, int dir);
void StopZoom(HWND hWnd);
void OnTimer(HWND hWnd, UINT_PTR id);

// WndProc & WinMain
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int);

// 초기화
void LoadImages(HWND hWnd) {
    g_hBmp[0] = (HBITMAP)LoadImage(NULL, L"짜앙구.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    g_hBmp[1] = (HBITMAP)LoadImage(NULL, L"강아지짤.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

    HDC hDC = GetDC(hWnd);
    for (int i = 0; i < 2; i++) {
        g_hMemDC[i] = CreateCompatibleDC(hDC);
        if (g_hBmp[i]) {
            SelectObject(g_hMemDC[i], g_hBmp[i]);
            GetObject(g_hBmp[i], sizeof(BITMAP), &g_bmpInfo[i]);
        }
    }
    ReleaseDC(hWnd, hDC);
}

void FreeImages() {
    for (int i = 0; i < 2; i++) {
        if (g_hMemDC[i]) { DeleteDC(g_hMemDC[i]); g_hMemDC[i] = NULL; }
        if (g_hBmp[i]) { DeleteObject(g_hBmp[i]); g_hBmp[i] = NULL; }
    }
}

void FreeCopied() {
    if (g_hCopiedDC) { DeleteDC(g_hCopiedDC); g_hCopiedDC = NULL; }
    if (g_hCopied) { DeleteObject(g_hCopied); g_hCopied = NULL; }
    g_copiedW = 0;
    g_copiedH = 0;
}

void InitApp(HWND hWnd) {
    srand((unsigned)time(NULL));
    g_curImg = 0;
    g_hasLens = FALSE;
    g_zoom = 1.0f;
    g_invertMode = FALSE;
    g_dragMode = DRAG_NONE;
    g_pasteCount = 0;
    g_dblCount = 0;
    g_fullPaste = FALSE;
    g_bouncing = FALSE;
    g_sizing = FALSE;
    g_zooming = FALSE;
    g_bounceDx = BOUNCE_STEP;
    g_bounceDy = BOUNCE_STEP;
    LoadImages(hWnd);
}

// 렌더링 헬퍼
// hFlip/vFlip: StretchBlt 음수 크기로 플립
void DrawBitmapEx(HDC dstDC,
    int dx, int dy, int dw, int dh,
    HDC srcDC,
    int sx, int sy, int sw, int sh,
    BOOL hFlip, BOOL vFlip, BOOL invert) {
    int srcX = sx, srcY = sy, srcW = sw, srcH = sh;
    if (hFlip) { srcX = sx + sw; srcW = -sw; }
    if (vFlip) { srcY = sy + sh; srcH = -sh; }
    DWORD rop = invert ? NOTSRCCOPY : SRCCOPY;
    SetStretchBltMode(dstDC, COLORONCOLOR);
    StretchBlt(dstDC, dx, dy, dw, dh, srcDC, srcX, srcY, srcW, srcH, rop);
}

// 렌더링
void DrawBackground(HDC hDC, HWND hWnd) {
    RECT rt;
    GetClientRect(hWnd, &rt);
    int iw = g_bmpInfo[g_curImg].bmWidth;
    int ih = g_bmpInfo[g_curImg].bmHeight;
    if (!iw || !ih) return;

    SetStretchBltMode(hDC, COLORONCOLOR);
    StretchBlt(hDC, 0, 0, rt.right, rt.bottom, g_hMemDC[g_curImg], 0, 0, iw, ih, SRCCOPY);
}

void DrawFullPaste(HDC hDC, HWND hWnd) {
    if (!g_hCopied || !g_hCopiedDC) return;
    RECT rt;
    GetClientRect(hWnd, &rt);
    SetStretchBltMode(hDC, COLORONCOLOR);
    StretchBlt(hDC, 0, 0, rt.right, rt.bottom, g_hCopiedDC, 0, 0, g_copiedW, g_copiedH, SRCCOPY);
}

void DrawPasteItems(HDC hDC) {
    if (!g_hCopied || !g_hCopiedDC) return;
    for (int i = 0; i < g_pasteCount; i++) {
        PasteItem* pi = &g_pasteItems[i];
        int dw = pi->rect.right - pi->rect.left;
        int dh = pi->rect.bottom - pi->rect.top;
        DrawBitmapEx(hDC,
            pi->rect.left, pi->rect.top, dw, dh,
            g_hCopiedDC, 0, 0, g_copiedW, g_copiedH,
            pi->hFlip, pi->vFlip, FALSE);
    }
}

void DrawDblItems(HDC hDC, HWND hWnd) {
    if (!g_hasLens || g_dblCount == 0) return;

    int iw = g_bmpInfo[g_curImg].bmWidth;
    int ih = g_bmpInfo[g_curImg].bmHeight;
    if (!iw || !ih) return;

    RECT rt;
    GetClientRect(hWnd, &rt);
    int cw = rt.right, ch = rt.bottom;

    // 돋보기가 원본 이미지에서 가리키는 영역 계산 (zoom 반영)
    int lw = g_lensRect.right - g_lensRect.left;
    int lh = g_lensRect.bottom - g_lensRect.top;
    float cx = (float)(g_lensRect.left + lw / 2) / cw * iw;
    float cy = (float)(g_lensRect.top + lh / 2) / ch * ih;
    float srcW = (float)iw / g_zoom * lw / cw;
    float srcH = (float)ih / g_zoom * lh / ch;

    int sx = (int)(cx - srcW / 2);
    int sy = (int)(cy - srcH / 2);
    int sw = (int)srcW;
    int sh = (int)srcH;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;
    if (sx + sw > iw) sx = iw - sw;
    if (sy + sh > ih) sy = ih - sh;
    if (sw < 1) sw = 1;
    if (sh < 1) sh = 1;

    for (int i = 0; i < g_dblCount; i++) {
        DblItem* di = &g_dblItems[i];
        int dw2 = di->rect.right - di->rect.left;
        int dh2 = di->rect.bottom - di->rect.top;
        SetStretchBltMode(hDC, COLORONCOLOR);
        StretchBlt(hDC, di->rect.left, di->rect.top, dw2, dh2, g_hMemDC[g_curImg], sx, sy, sw, sh, SRCCOPY);

        // 초록 테두리
        HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 200, 0));
        HPEN old = (HPEN)SelectObject(hDC, pen);
        SelectObject(hDC, GetStockObject(NULL_BRUSH));
        Rectangle(hDC, di->rect.left, di->rect.top, di->rect.right, di->rect.bottom);
        SelectObject(hDC, old);
        DeleteObject(pen);
    }
}

void DrawLens(HDC hDC, HWND hWnd) {
    if (!g_hasLens) return;

    int iw = g_bmpInfo[g_curImg].bmWidth;
    int ih = g_bmpInfo[g_curImg].bmHeight;
    if (!iw || !ih) return;

    RECT rt;
    GetClientRect(hWnd, &rt);
    int cw = rt.right, ch = rt.bottom;

    int lx = g_lensRect.left;
    int ly = g_lensRect.top;
    int lw = g_lensRect.right - g_lensRect.left;
    int lh = g_lensRect.bottom - g_lensRect.top;
    if (lw <= 0 || lh <= 0) return;

    // zoom 클수록 원본에서 작은 영역 -> 확대 효과
    float cx = (float)(lx + lw / 2) / cw * iw;
    float cy = (float)(ly + lh / 2) / ch * ih;
    float srcW = (float)iw / g_zoom * lw / cw;
    float srcH = (float)ih / g_zoom * lh / ch;

    int sx = (int)(cx - srcW / 2);
    int sy = (int)(cy - srcH / 2);
    int sw = (int)srcW;
    int sh = (int)srcH;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;
    if (sx + sw > iw) sx = iw - sw;
    if (sy + sh > ih) sy = ih - sh;
    if (sw < 1) sw = 1;
    if (sh < 1) sh = 1;

    DrawBitmapEx(hDC, lx, ly, lw, lh,
        g_hMemDC[g_curImg], sx, sy, sw, sh,
        FALSE, FALSE, g_invertMode);

    // 빨간 테두리
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
    HPEN old = (HPEN)SelectObject(hDC, pen);
    SelectObject(hDC, GetStockObject(NULL_BRUSH));
    Rectangle(hDC, lx, ly, g_lensRect.right, g_lensRect.bottom);
    SelectObject(hDC, old);
    DeleteObject(pen);
}

void DrawScene(HDC hDC, HWND hWnd) {
    RECT rt;
    GetClientRect(hWnd, &rt);

    // 더블버퍼링: 오프스크린 DC에 모두 그린 뒤 한번에 출력
    HDC mDC = CreateCompatibleDC(hDC);
    HBITMAP mBmp = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
    HBITMAP mOld = (HBITMAP)SelectObject(mDC, mBmp);

    FillRect(mDC, &rt, (HBRUSH)GetStockObject(BLACK_BRUSH));

    if (g_fullPaste)
        DrawFullPaste(mDC, hWnd);   // f: 화면 전체에 복사본
    else
        DrawBackground(mDC, hWnd);  // 현재 이미지 배경

    DrawPasteItems(mDC);            // p: 붙여넣기 항목들
    DrawDblItems(mDC, hWnd);        // 더블클릭 복사 항목들
    DrawLens(mDC, hWnd);            // 돋보기

    BitBlt(hDC, 0, 0, rt.right, rt.bottom, mDC, 0, 0, SRCCOPY);

    SelectObject(mDC, mOld);
    DeleteObject(mBmp);
    DeleteDC(mDC);
}

// 고무줄 (XOR 방식)
void DrawRubberRect(HWND hWnd, RECT r) {
    HDC hDC = GetDC(hWnd);
    int oldRop = SetROP2(hDC, R2_NOT);
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HPEN oldPen = (HPEN)SelectObject(hDC, pen);
    SelectObject(hDC, GetStockObject(NULL_BRUSH));
    Rectangle(hDC, r.left, r.top, r.right, r.bottom);
    SelectObject(hDC, oldPen);
    DeleteObject(pen);
    SetROP2(hDC, oldRop);
    ReleaseDC(hWnd, hDC);
}

// 돋보기 헬퍼
DragMode GetDragMode(POINT pt) {
    if (!g_hasLens) return DRAG_NEW;

    int l = g_lensRect.left, r = g_lensRect.right;
    int t = g_lensRect.top, b = g_lensRect.bottom;
    int em = EDGE_MARGIN;

    BOOL onLeft = (pt.x >= l - em && pt.x <= l + em);
    BOOL onRight = (pt.x >= r - em && pt.x <= r + em);
    BOOL onTop = (pt.y >= t - em && pt.y <= t + em);
    BOOL onBottom = (pt.y >= b - em && pt.y <= b + em);
    BOOL inX = (pt.x > l + em && pt.x < r - em);
    BOOL inY = (pt.y > t + em && pt.y < b - em);

    if ((onLeft || onRight) && (onTop || onBottom)) return DRAG_RESIZE_XY;
    if ((onLeft || onRight) && inY)                 return DRAG_RESIZE_X;
    if ((onTop || onBottom) && inX)                return DRAG_RESIZE_Y;
    if (pt.x >= l && pt.x <= r && pt.y >= t && pt.y <= b) return DRAG_MOVE;

    return DRAG_NEW;
}

void ClampLens() {
    RECT rt;
    GetClientRect(g_hWnd, &rt);
    int w = g_lensRect.right - g_lensRect.left;
    int h = g_lensRect.bottom - g_lensRect.top;
    if (w < 10) w = 10;
    if (h < 10) h = 10;
    if (g_lensRect.left < 0) { g_lensRect.left = 0; g_lensRect.right = w; }
    if (g_lensRect.top < 0) { g_lensRect.top = 0; g_lensRect.bottom = h; }
    if (g_lensRect.right > rt.right) { g_lensRect.right = rt.right;  g_lensRect.left = rt.right - w; }
    if (g_lensRect.bottom > rt.bottom) { g_lensRect.bottom = rt.bottom; g_lensRect.top = rt.bottom - h; }
}

void MoveLens(int dx, int dy) {
    if (!g_hasLens) return;
    g_lensRect.left += dx; g_lensRect.right += dx;
    g_lensRect.top += dy; g_lensRect.bottom += dy;
    ClampLens();
}

// 복사/붙여넣기
void CopyLens(HWND hWnd) {
    if (!g_hasLens) return;
    int lw = g_lensRect.right - g_lensRect.left;
    int lh = g_lensRect.bottom - g_lensRect.top;
    if (lw <= 0 || lh <= 0) return;

    FreeCopied();

    // 화면 전체를 오프스크린에 렌더 -> 돋보기 영역만 잘라내기
    HDC  hdc = GetDC(hWnd);
    RECT rt;
    GetClientRect(hWnd, &rt);

    HDC sceneDC = CreateCompatibleDC(hdc);
    HBITMAP sceneBmp = CreateCompatibleBitmap(hdc, rt.right, rt.bottom);
    HBITMAP sceneOld = (HBITMAP)SelectObject(sceneDC, sceneBmp);
    DrawScene(sceneDC, hWnd);

    g_hCopied = CreateCompatibleBitmap(hdc, lw, lh);
    g_hCopiedDC = CreateCompatibleDC(hdc);
    SelectObject(g_hCopiedDC, g_hCopied);
    BitBlt(g_hCopiedDC, 0, 0, lw, lh, sceneDC, g_lensRect.left, g_lensRect.top, SRCCOPY);
    g_copiedW = lw;
    g_copiedH = lh;

    SelectObject(sceneDC, sceneOld);
    DeleteObject(sceneBmp);
    DeleteDC(sceneDC);
    ReleaseDC(hWnd, hdc);
}

void AddPasteItem(HWND hWnd) {
    if (!g_hCopied) return;
    if (g_pasteCount >= MAX_PASTE) return;

    RECT rt;
    GetClientRect(hWnd, &rt);
    int cw = rt.right, ch = rt.bottom;

    // 돋보기 절반 크기
    int pw = (g_lensRect.right - g_lensRect.left) / 2;
    int ph = (g_lensRect.bottom - g_lensRect.top) / 2;
    if (pw < 10) pw = 10;
    if (ph < 10) ph = 10;

    int maxX = cw - pw; if (maxX < 1) maxX = 1;
    int maxY = ch - ph; if (maxY < 1) maxY = 1;
    int rx = rand() % maxX;
    int ry = rand() % maxY;

    PasteItem* pi = &g_pasteItems[g_pasteCount++];
    pi->rect.left = rx;
    pi->rect.top = ry;
    pi->rect.right = rx + pw;
    pi->rect.bottom = ry + ph;
    pi->hFlip = FALSE;
    pi->vFlip = FALSE;
}

void FlipH() {
    for (int i = 0; i < g_pasteCount; i++)
        g_pasteItems[i].hFlip = !g_pasteItems[i].hFlip;
}

void FlipV() {
    for (int i = 0; i < g_pasteCount; i++)
        g_pasteItems[i].vFlip = !g_pasteItems[i].vFlip;
}

// 리셋
void ResetAll(HWND hWnd) {
    if (g_bouncing) StopBounce(hWnd);
    if (g_sizing)   StopSizing(hWnd);
    if (g_zooming)  StopZoom(hWnd);

    g_hasLens = FALSE;
    g_zoom = 1.0f;
    g_invertMode = FALSE;
    g_fullPaste = FALSE;
    g_pasteCount = 0;
    g_dblCount = 0;
    g_dragMode = DRAG_NONE;
    g_rubberVisible = FALSE;

    InvalidateRect(hWnd, NULL, FALSE);
}

// 키 입력
void HandleKey(HWND hWnd, int key) {
    switch (key) {
    case '1':
        g_curImg = 0;
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case '2':
        g_curImg = 1;
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'E':                           // 돋보기1: 확대
        if (!g_hasLens) break;
        StartZoom(hWnd, +1);
        break;
    case 'S':                           // 돋보기2: 축소
        if (!g_hasLens) break;
        StartZoom(hWnd, -1);
        break;
    case 'B':                           // 제자리
        StopZoom(hWnd);
        g_zoom = 1.0f;
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'C':                           // 복사
        CopyLens(hWnd);
        break;
    case 'P':                           // 붙여넣기
        AddPasteItem(hWnd);
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'F':                           // 전체 붙여넣기 토글
        if (!g_hCopied) break;
        g_fullPaste = !g_fullPaste;
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case VK_LEFT:
        MoveLens(-ARROW_STEP, 0);
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case VK_RIGHT:
        MoveLens(+ARROW_STEP, 0);
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case VK_UP:
        MoveLens(0, -ARROW_STEP);
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case VK_DOWN:
        MoveLens(0, +ARROW_STEP);
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'H':                           // 좌우 반전
        FlipH();
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'V':                           // 상하 반전
        FlipV();
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'M':                           // 튕기기 토글
        if (!g_hasLens) break;
        if (g_bouncing) StopBounce(hWnd);
        else            StartBounce(hWnd);
        break;
    case 'N':                           // 크기변경 애니메이션 토글
        if (!g_hasLens) break;
        if (g_sizing) StopSizing(hWnd);
        else          StartSizing(hWnd);
        break;
    case 'I':                           // 색 반전 토글
        if (!g_hasLens) break;
        g_invertMode = !g_invertMode;
        InvalidateRect(hWnd, NULL, FALSE);
        break;
    case 'R':
        ResetAll(hWnd);
        break;
    case 'Q':
        DestroyWindow(hWnd);
        break;
    }
}

// 마우스 입력
void HandleLButtonDown(HWND hWnd, int x, int y) {
    POINT pt = { x, y };
    g_ptDown = pt;
    g_lensRectOld = g_lensRect;
    g_rubberEnd = pt;
    g_dragMode = GetDragMode(pt);
    g_rubberVisible = FALSE;
    SetCapture(hWnd);
}

void HandleMouseMove(HWND hWnd, int x, int y) {
    if (g_dragMode == DRAG_NONE) return;
    POINT pt = { x, y };

    if (g_dragMode == DRAG_NEW) {
        // 고무줄: XOR로 이전 것 지우고 새로 그리기
        if (g_rubberVisible) {
            RECT prev;
            prev.left = min(g_ptDown.x, g_rubberEnd.x);
            prev.top = min(g_ptDown.y, g_rubberEnd.y);
            prev.right = max(g_ptDown.x, g_rubberEnd.x);
            prev.bottom = max(g_ptDown.y, g_rubberEnd.y);
            DrawRubberRect(hWnd, prev);
        }
        g_rubberEnd = pt;
        RECT cur;
        cur.left = min(g_ptDown.x, g_rubberEnd.x);
        cur.top = min(g_ptDown.y, g_rubberEnd.y);
        cur.right = max(g_ptDown.x, g_rubberEnd.x);
        cur.bottom = max(g_ptDown.y, g_rubberEnd.y);
        DrawRubberRect(hWnd, cur);
        g_rubberVisible = TRUE;
        return;
    }

    int dx = pt.x - g_ptDown.x;
    int dy = pt.y - g_ptDown.y;

    if (g_dragMode == DRAG_MOVE) {
        g_lensRect.left = g_lensRectOld.left + dx;
        g_lensRect.right = g_lensRectOld.right + dx;
        g_lensRect.top = g_lensRectOld.top + dy;
        g_lensRect.bottom = g_lensRectOld.bottom + dy;
        ClampLens();
    }
    else if (g_dragMode == DRAG_RESIZE_X) {
        int midX = (g_lensRectOld.left + g_lensRectOld.right) / 2;
        if (g_ptDown.x <= midX) {
            g_lensRect.left = g_lensRectOld.left + dx;
            g_lensRect.right = g_lensRectOld.right;
        }
        else {
            g_lensRect.left = g_lensRectOld.left;
            g_lensRect.right = g_lensRectOld.right + dx;
        }
        if (g_lensRect.right - g_lensRect.left < 10)
            g_lensRect.right = g_lensRect.left + 10;
    }
    else if (g_dragMode == DRAG_RESIZE_Y) {
        int midY = (g_lensRectOld.top + g_lensRectOld.bottom) / 2;
        if (g_ptDown.y <= midY) {
            g_lensRect.top = g_lensRectOld.top + dy;
            g_lensRect.bottom = g_lensRectOld.bottom;
        }
        else {
            g_lensRect.top = g_lensRectOld.top;
            g_lensRect.bottom = g_lensRectOld.bottom + dy;
        }
        if (g_lensRect.bottom - g_lensRect.top < 10)
            g_lensRect.bottom = g_lensRect.top + 10;
    }
    else if (g_dragMode == DRAG_RESIZE_XY) {
        int midX = (g_lensRectOld.left + g_lensRectOld.right) / 2;
        int midY = (g_lensRectOld.top + g_lensRectOld.bottom) / 2;
        if (g_ptDown.x <= midX) {
            g_lensRect.left = g_lensRectOld.left + dx;
            g_lensRect.right = g_lensRectOld.right;
        }
        else {
            g_lensRect.left = g_lensRectOld.left;
            g_lensRect.right = g_lensRectOld.right + dx;
        }
        if (g_ptDown.y <= midY) {
            g_lensRect.top = g_lensRectOld.top + dy;
            g_lensRect.bottom = g_lensRectOld.bottom;
        }
        else {
            g_lensRect.top = g_lensRectOld.top;
            g_lensRect.bottom = g_lensRectOld.bottom + dy;
        }
        if (g_lensRect.right - g_lensRect.left < 10) g_lensRect.right = g_lensRect.left + 10;
        if (g_lensRect.bottom - g_lensRect.top < 10) g_lensRect.bottom = g_lensRect.top + 10;
    }

    InvalidateRect(hWnd, NULL, FALSE);
}

void HandleLButtonUp(HWND hWnd, int x, int y) {
    if (g_dragMode == DRAG_NEW) {
        // 고무줄 마지막 지우기
        if (g_rubberVisible) {
            RECT prev;
            prev.left = min(g_ptDown.x, g_rubberEnd.x);
            prev.top = min(g_ptDown.y, g_rubberEnd.y);
            prev.right = max(g_ptDown.x, g_rubberEnd.x);
            prev.bottom = max(g_ptDown.y, g_rubberEnd.y);
            DrawRubberRect(hWnd, prev);
            g_rubberVisible = FALSE;
        }
        // 돋보기 확정
        g_lensRect.left = min(g_ptDown.x, x);
        g_lensRect.top = min(g_ptDown.y, y);
        g_lensRect.right = max(g_ptDown.x, x);
        g_lensRect.bottom = max(g_ptDown.y, y);
        if ((g_lensRect.right - g_lensRect.left) >= 10 && (g_lensRect.bottom - g_lensRect.top) >= 10) g_hasLens = TRUE;
    }

    g_dragMode = DRAG_NONE;
    ReleaseCapture();
    InvalidateRect(hWnd, NULL, FALSE);
}

void HandleLButtonDblClk(HWND hWnd, int x, int y) {
    if (!g_hasLens) {
        // 돋보기 없으면 클릭 위치 중심으로 기본 크기 돋보기 생성
        g_lensRect.left = x - 80;
        g_lensRect.top = y - 80;
        g_lensRect.right = x + 80;
        g_lensRect.bottom = y + 80;
        ClampLens();
        g_hasLens = TRUE;
        InvalidateRect(hWnd, NULL, FALSE);
        return;
    }

    if (g_dblCount >= MAX_DBL) {
        // 11번째: 전부 삭제
        g_dblCount = 0;
        InvalidateRect(hWnd, NULL, FALSE);
        return;
    }

    RECT rt;
    GetClientRect(hWnd, &rt);
    int cw = rt.right, ch = rt.bottom;
    int lw = g_lensRect.right - g_lensRect.left;
    int lh = g_lensRect.bottom - g_lensRect.top;

    int maxX = cw - lw; if (maxX < 1) maxX = 1;
    int maxY = ch - lh; if (maxY < 1) maxY = 1;
    int rx = rand() % maxX;
    int ry = rand() % maxY;

    g_dblItems[g_dblCount].rect.left = rx;
    g_dblItems[g_dblCount].rect.top = ry;
    g_dblItems[g_dblCount].rect.right = rx + lw;
    g_dblItems[g_dblCount].rect.bottom = ry + lh;
    g_dblCount++;

    InvalidateRect(hWnd, NULL, FALSE);
}

// 애니메이션
void StartBounce(HWND hWnd) {
    g_bouncing = TRUE;
    g_bounceDx = BOUNCE_STEP;
    g_bounceDy = BOUNCE_STEP;
    SetTimer(hWnd, TIMER_BOUNCE, TIMER_INTERVAL, NULL);
}

void StopBounce(HWND hWnd) {
    g_bouncing = FALSE;
    KillTimer(hWnd, TIMER_BOUNCE);
}

void StartSizing(HWND hWnd) {
    g_sizing = TRUE;
    g_sizingDir = +1;
    g_sizingOffset = 0;
    g_lensRectBase = g_lensRect;
    SetTimer(hWnd, TIMER_SIZING, TIMER_INTERVAL, NULL);
}

void StopSizing(HWND hWnd) {
    g_sizing = FALSE;
    g_lensRect = g_lensRectBase;    // 원래 크기 복원
    KillTimer(hWnd, TIMER_SIZING);
    InvalidateRect(hWnd, NULL, FALSE);
}

void StartZoom(HWND hWnd, int dir) {
    if (g_zooming && g_zoomDir == dir) return;
    g_zooming = TRUE;
    g_zoomDir = dir;
    SetTimer(hWnd, TIMER_ZOOM, TIMER_INTERVAL, NULL);
}

void StopZoom(HWND hWnd) {
    g_zooming = FALSE;
    KillTimer(hWnd, TIMER_ZOOM);
}

void OnTimer(HWND hWnd, UINT_PTR id) {
    if (id == TIMER_BOUNCE && g_bouncing) {
        RECT rt;
        GetClientRect(hWnd, &rt);
        int lw = g_lensRect.right - g_lensRect.left;
        int lh = g_lensRect.bottom - g_lensRect.top;

        g_lensRect.left += g_bounceDx;
        g_lensRect.right += g_bounceDx;
        g_lensRect.top += g_bounceDy;
        g_lensRect.bottom += g_bounceDy;

        if (g_lensRect.left <= 0) {
            g_lensRect.left = 0; g_lensRect.right = lw;
            g_bounceDx = abs(g_bounceDx);
        }
        if (g_lensRect.right >= rt.right) {
            g_lensRect.right = rt.right; g_lensRect.left = rt.right - lw;
            g_bounceDx = -abs(g_bounceDx);
        }
        if (g_lensRect.top <= 0) {
            g_lensRect.top = 0; g_lensRect.bottom = lh;
            g_bounceDy = abs(g_bounceDy);
        }
        if (g_lensRect.bottom >= rt.bottom) {
            g_lensRect.bottom = rt.bottom; g_lensRect.top = rt.bottom - lh;
            g_bounceDy = -abs(g_bounceDy);
        }
        InvalidateRect(hWnd, NULL, FALSE);
    }

    if (id == TIMER_SIZING && g_sizing) {
        g_sizingOffset += SIZING_STEP * g_sizingDir;
        if (g_sizingOffset >= SIZING_MAX) { g_sizingOffset = SIZING_MAX; g_sizingDir = -1; }
        if (g_sizingOffset <= -SIZING_MAX / 2) { g_sizingOffset = -SIZING_MAX / 2; g_sizingDir = +1; }

        int cx = (g_lensRectBase.left + g_lensRectBase.right) / 2;
        int cy = (g_lensRectBase.top + g_lensRectBase.bottom) / 2;
        int hw = (g_lensRectBase.right - g_lensRectBase.left) / 2 + g_sizingOffset;
        int hh = (g_lensRectBase.bottom - g_lensRectBase.top) / 2 + g_sizingOffset;
        if (hw < 10) hw = 10;
        if (hh < 10) hh = 10;
        g_lensRect.left = cx - hw;
        g_lensRect.top = cy - hh;
        g_lensRect.right = cx + hw;
        g_lensRect.bottom = cy + hh;
        InvalidateRect(hWnd, NULL, FALSE);
    }

    if (id == TIMER_ZOOM && g_zooming) {
        g_zoom += ZOOM_STEP_F * g_zoomDir;
        // 최대/최소 도달 시 1.0으로 순환
        if (g_zoomDir > 0 && g_zoom >= ZOOM_MAX) g_zoom = 1.0f;
        if (g_zoomDir < 0 && g_zoom <= ZOOM_MIN) g_zoom = 1.0f;
        InvalidateRect(hWnd, NULL, FALSE);
    }
}

LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"windows program 1";
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    HWND hWnd;
    MSG Message;
    WNDCLASSEX WndClass;
    g_hInst = hInstance;

    WndClass.cbSize = sizeof(WndClass);
    WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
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
    hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 1024, 768, NULL, NULL, hInstance, NULL);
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
    HDC hDC;

    switch (uMsg) {
    case WM_CREATE:
        g_hWnd = hWnd;
        InitApp(hWnd);
        break;

    case WM_PAINT:
        hDC = BeginPaint(hWnd, &ps);
        DrawScene(hDC, hWnd);
        EndPaint(hWnd, &ps);
        break;

    case WM_KEYDOWN:
        HandleKey(hWnd, (int)wParam);
        break;

    case WM_LBUTTONDOWN:
        HandleLButtonDown(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_MOUSEMOVE:
        HandleMouseMove(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_LBUTTONUP:
        HandleLButtonUp(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_LBUTTONDBLCLK:
        HandleLButtonDblClk(hWnd, LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_TIMER:
        OnTimer(hWnd, (UINT_PTR)wParam);
        break;

    case WM_DESTROY:
        if (g_bouncing) KillTimer(hWnd, TIMER_BOUNCE);
        if (g_sizing)   KillTimer(hWnd, TIMER_SIZING);
        if (g_zooming)  KillTimer(hWnd, TIMER_ZOOM);
        FreeImages();
        FreeCopied();
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}