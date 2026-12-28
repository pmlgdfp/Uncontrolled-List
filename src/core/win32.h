// Declaracoes Win32 minimas (x86, stdcall) usadas pelo plugin - evita depender de windows.h
#pragma once
#define NULL 0
typedef unsigned long DWORD;
typedef int BOOL;
typedef long LONG;
typedef unsigned int UINT;
typedef unsigned long COLORREF;
typedef void *HANDLE;
typedef struct HDC__ *HDC;
typedef struct HBRUSH__ *HBRUSH;
typedef struct HPEN__ *HPEN;
typedef struct HBITMAP__ *HBITMAP;
typedef struct HFONT__ *HFONT;
typedef void *HGDIOBJ;
typedef struct HINSTANCE__ *HINSTANCE;
typedef void *LPVOID;
typedef unsigned int size_t;
typedef struct tagPOINT { LONG x; LONG y; } POINT;
typedef struct tagRECT { LONG left; LONG top; LONG right; LONG bottom; } RECT;
typedef struct tagSIZE { LONG cx; LONG cy; } SIZE;
#define WINAPI __stdcall
typedef struct HWND__ *HWND;
typedef struct HHOOK__ *HHOOK;
typedef long LRESULT;
typedef unsigned int WPARAM;
typedef long LPARAM;
typedef LRESULT (__stdcall *HOOKPROC)(int, WPARAM, LPARAM);
typedef struct tagMOUSEHOOKSTRUCTEX { POINT pt; HWND hwnd; UINT wHitTestCode; DWORD dwExtraInfo; DWORD mouseData; } MOUSEHOOKSTRUCTEX;
#define WH_MOUSE 7
#define WM_MOUSEWHEEL 0x020A

#define TRUE 1
#define FALSE 0
#define RGB(r, g, b) ((COLORREF)(((unsigned char)(r) | ((unsigned short)((unsigned char)(g)) << 8)) | (((DWORD)(unsigned char)(b)) << 16)))
#define TRANSPARENT 1
#define PS_SOLID 0
#define ANSI_CHARSET 0
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define CLEARTYPE_QUALITY 5
#define FIXED_PITCH 1
#define FF_MODERN (3 << 4)
#define FF_SWISS (2 << 4)
#define DEFAULT_PITCH 0
#define HEAP_ZERO_MEMORY 0x00000008

extern "C" {
__declspec(dllimport) HANDLE WINAPI GetProcessHeap(void);
__declspec(dllimport) LPVOID WINAPI HeapAlloc(HANDLE, DWORD, size_t);
__declspec(dllimport) BOOL WINAPI HeapFree(HANDLE, DWORD, LPVOID);
__declspec(dllimport) DWORD WINAPI GetTickCount(void);
__declspec(dllimport) HBRUSH WINAPI CreateSolidBrush(COLORREF);
__declspec(dllimport) int WINAPI FillRect(HDC, const RECT *, HBRUSH);
__declspec(dllimport) int WINAPI FrameRect(HDC, const RECT *, HBRUSH);
__declspec(dllimport) BOOL WINAPI DeleteObject(HGDIOBJ);
__declspec(dllimport) HPEN WINAPI CreatePen(int, int, COLORREF);
__declspec(dllimport) HGDIOBJ WINAPI SelectObject(HDC, HGDIOBJ);
__declspec(dllimport) BOOL WINAPI Ellipse(HDC, int, int, int, int);
__declspec(dllimport) HGDIOBJ WINAPI GetStockObject(int);
__declspec(dllimport) HHOOK WINAPI SetWindowsHookExA(int, HOOKPROC, HINSTANCE, DWORD);
__declspec(dllimport) BOOL WINAPI UnhookWindowsHookEx(HHOOK);
__declspec(dllimport) LRESULT WINAPI CallNextHookEx(HHOOK, int, WPARAM, LPARAM);
__declspec(dllimport) HWND WINAPI WindowFromPoint(POINT);
__declspec(dllimport) BOOL WINAPI ScreenToClient(HWND, POINT *);
__declspec(dllimport) short WINAPI GetKeyState(int);
__declspec(dllimport) BOOL WINAPI PostMessageA(HWND, UINT, WPARAM, LPARAM);
__declspec(dllimport) void WINAPI keybd_event(unsigned char, unsigned char, DWORD, unsigned long);
__declspec(dllimport) COLORREF WINAPI GetPixel(HDC, int, int);
__declspec(dllimport) BOOL WINAPI GetClientRect(HWND, RECT *);
__declspec(dllimport) DWORD WINAPI GetWindowThreadProcessId(HWND, DWORD *);
__declspec(dllimport) DWORD WINAPI GetCurrentProcessId(void);
__declspec(dllimport) DWORD WINAPI GetCurrentThreadId(void);
#define NULL_BRUSH 5
__declspec(dllimport) BOOL WINAPI MoveToEx(HDC, int, int, POINT *);
__declspec(dllimport) BOOL WINAPI LineTo(HDC, int, int);
__declspec(dllimport) COLORREF WINAPI SetTextColor(HDC, COLORREF);
__declspec(dllimport) int WINAPI SetBkMode(HDC, int);
__declspec(dllimport) COLORREF WINAPI SetBkColor(HDC, COLORREF);
__declspec(dllimport) int WINAPI SetROP2(HDC, int);
__declspec(dllimport) HBITMAP WINAPI CreateBitmap(int, int, UINT, UINT, const void *);
__declspec(dllimport) HBRUSH WINAPI CreatePatternBrush(HBITMAP);
__declspec(dllimport) HWND WINAPI FindWindowExA(HWND, HWND, const char *, const char *);
__declspec(dllimport) LRESULT WINAPI SendMessageA(HWND, UINT, WPARAM, LPARAM);
__declspec(dllimport) BOOL WINAPI TextOutA(HDC, int, int, const char *, int);
__declspec(dllimport) BOOL WINAPI GetTextExtentPoint32A(HDC, const char *, int, SIZE *);
__declspec(dllimport) HANDLE WINAPI AddFontMemResourceEx(void *, DWORD, void *, DWORD *);
__declspec(dllimport) BOOL WINAPI RemoveFontMemResourceEx(HANDLE);
__declspec(dllimport) HFONT WINAPI CreateFontA(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, const char *);
}

// ---- v100: ecra inteiro (F11) e teclado
typedef struct HMONITOR__ *HMONITOR;
typedef struct tagWINDOWPLACEMENT { UINT length; UINT flags; UINT showCmd; POINT ptMinPosition; POINT ptMaxPosition; RECT rcNormalPosition; } WINDOWPLACEMENT;
typedef struct tagMONITORINFO { DWORD cbSize; RECT rcMonitor; RECT rcWork; DWORD dwFlags; } MONITORINFO;
#define WH_KEYBOARD 2
extern "C" {
__declspec(dllimport) LONG WINAPI GetWindowLongA(HWND, int);
__declspec(dllimport) LONG WINAPI SetWindowLongA(HWND, int, LONG);
__declspec(dllimport) BOOL WINAPI GetWindowPlacement(HWND, WINDOWPLACEMENT *);
__declspec(dllimport) BOOL WINAPI SetWindowPlacement(HWND, const WINDOWPLACEMENT *);
__declspec(dllimport) HMONITOR WINAPI MonitorFromWindow(HWND, DWORD);
__declspec(dllimport) BOOL WINAPI GetMonitorInfoA(HMONITOR, MONITORINFO *);
__declspec(dllimport) BOOL WINAPI SetWindowPos(HWND, HWND, int, int, int, int, UINT);
__declspec(dllimport) HWND WINAPI GetAncestor(HWND, UINT);
__declspec(dllimport) HWND WINAPI GetActiveWindow(void);
__declspec(dllimport) HWND WINAPI GetForegroundWindow(void);
__declspec(dllimport) BOOL WINAPI SetForegroundWindow(HWND);
__declspec(dllimport) BOOL WINAPI ShowWindow(HWND, int);
__declspec(dllimport) BOOL WINAPI IsZoomed(HWND);
}
// ---- v112: janela APP (mapa)
extern "C" {
__declspec(dllimport) BOOL WINAPI Polyline(HDC, const POINT *, int);
__declspec(dllimport) BOOL WINAPI Polygon(HDC, const POINT *, int);
__declspec(dllimport) int WINAPI SaveDC(HDC);
__declspec(dllimport) int WINAPI SetTextCharacterExtra(HDC, int);
__declspec(dllimport) BOOL WINAPI RestoreDC(HDC, int);
__declspec(dllimport) int WINAPI IntersectClipRect(HDC, int, int, int, int);
}
// ---- v123: copia do fundo do radar (para tirar do ecra os avioes no chao)
extern "C" {
__declspec(dllimport) HDC WINAPI CreateCompatibleDC(HDC);
__declspec(dllimport) HBITMAP WINAPI CreateCompatibleBitmap(HDC, int, int);
__declspec(dllimport) BOOL WINAPI DeleteDC(HDC);
__declspec(dllimport) BOOL WINAPI BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
__declspec(dllimport) int WINAPI GetClipBox(HDC, RECT *);
struct LFR_BMI { DWORD size; LONG w, h; unsigned short planes, bits; DWORD comp, img; LONG xp, yp; DWORD used, imp, pal; };
typedef struct HCUR__ *HCURSOR; struct LFR_ICI { BOOL icon; DWORD hx, hy; HBITMAP mask, color; };
__declspec(dllimport) HCURSOR WINAPI GetCursor(void);
__declspec(dllimport) HCURSOR WINAPI SetCursor(HCURSOR);
__declspec(dllimport) HCURSOR WINAPI LoadCursorA(HINSTANCE, const char *);
__declspec(dllimport) HCURSOR WINAPI LoadCursorFromFileA(const char *);
__declspec(dllimport) BOOL WINAPI GetIconInfo(HCURSOR, LFR_ICI *);
__declspec(dllimport) HBITMAP WINAPI CreateDIBSection(HDC, const LFR_BMI *, UINT, void **, HANDLE, DWORD);
__declspec(dllimport) BOOL WINAPI GdiFlush(void);
}
#ifndef SRCCOPY
#define SRCCOPY 0x00CC0020
#endif
