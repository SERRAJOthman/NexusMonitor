#ifndef UNICODE
#define UNICODE
#endif
#define _WIN32_WINNT 0x0500
#include "app_binary.h"
#include <shlobj.h>
#include <stdio.h>
#include <wchar.h>
#include <windows.h>


#define IDC_INSTALL_BUTTON 101

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

void InstallApp(HWND hwnd) {
  wchar_t userProfile[MAX_PATH];
  wchar_t installPath[MAX_PATH];

  // Clear buffers
  memset(userProfile, 0, sizeof(userProfile));
  memset(installPath, 0, sizeof(installPath));

  // Get Desktop path
  if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOP, NULL, 0, userProfile))) {
    // Safe string concatenation
    wcscpy(installPath, userProfile);
    wcscat(installPath, L"\\NexusMonitor.exe");

    FILE *f = _wfopen(installPath, L"wb");
    if (f) {
      size_t written = fwrite(app_binary_data, 1, app_binary_size, f);
      fclose(f);

      if (written == app_binary_size) {
        MessageBoxW(hwnd,
                    L"Installation Successful!\n'NexusMonitor.exe' has been "
                    L"installed to your Desktop.",
                    L"Success", MB_OK | MB_ICONINFORMATION);
      } else {
        MessageBoxW(hwnd, L"Write Error! Disk full?", L"Error",
                    MB_OK | MB_ICONERROR);
      }
    } else {
      DWORD err = GetLastError();
      wchar_t errorMsg[1024];

      // Build error message safely
      wcscpy(errorMsg, L"Could not write to:\n");
      wcscat(errorMsg, installPath);
      wcscat(errorMsg,
             L"\n\nReasons:\n1. App running?\n2. Permissions?\n\nError Code: ");

      wchar_t errNum[16];
      _ultow(err, errNum, 10);
      wcscat(errorMsg, errNum);

      MessageBoxW(hwnd, errorMsg, L"Installation Failed", MB_OK | MB_ICONERROR);
    }
  } else {
    MessageBoxW(hwnd, L"Could not find Desktop folder.", L"Error",
                MB_OK | MB_ICONERROR);
  }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
  const wchar_t CLASS_NAME[] = L"InstallerClass";

  WNDCLASSW wc = {0};
  wc.lpfnWndProc = WindowProc;
  wc.hInstance = hInstance;
  wc.lpszClassName = CLASS_NAME;
  wc.hbrBackground = CreateSolidBrush(RGB(20, 20, 25));
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);

  // Load Icon safely - use ID 0 if named resource fails
  // Assuming "ICON" is defined in RC. If not, this might fail, so we can omit
  // or try: wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(100)); // if we gave
  // it an ID

  RegisterClassW(&wc);

  int w = 450;
  int h = 280;
  int screenW = GetSystemMetrics(SM_CXSCREEN);
  int screenH = GetSystemMetrics(SM_CYSCREEN);
  int x = (screenW - w) / 2;
  int y = (screenH - h) / 2;

  HWND hwnd =
      CreateWindowExW(0, CLASS_NAME, L"Nexus Monitor Installer",
                      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                      x, y, w, h, NULL, NULL, hInstance, NULL);

  if (hwnd == NULL)
    return 0;

  ShowWindow(hwnd, nCmdShow);

  MSG msg = {0};
  while (GetMessage(&msg, NULL, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam,
                            LPARAM lParam) {
  switch (uMsg) {
  case WM_CREATE: {
    HFONT hFont =
        CreateFontW(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                    OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                    ANTIALIASED_QUALITY, VARIABLE_PITCH, L"Arial");

    HWND hStatic = CreateWindowW(L"STATIC", L"NEXUS MONITOR INSTALLER",
                                 WS_VISIBLE | WS_CHILD | SS_CENTER, 20, 30, 400,
                                 30, hwnd, NULL, NULL, NULL);
    SendMessage(hStatic, WM_SETFONT, (WPARAM)hFont, TRUE);

    CreateWindowW(L"STATIC", L"Ready to deploy system monitor to Desktop.",
                  WS_VISIBLE | WS_CHILD | SS_CENTER, 20, 70, 400, 40, hwnd,
                  NULL, NULL, NULL);

    HWND hBtn = CreateWindowW(
        L"BUTTON", L"INSTALL SYSTEM",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 125, 140, 200,
        50, hwnd, (HMENU)IDC_INSTALL_BUTTON, NULL, NULL);
    SendMessage(hBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
  }
    return 0;

  case WM_CTLCOLORSTATIC: {
    HDC hdcStatic = (HDC)wParam;
    SetTextColor(hdcStatic, RGB(0, 255, 200));
    SetBkMode(hdcStatic, TRANSPARENT);
    return (LRESULT)GetStockObject(NULL_BRUSH);
  }

  case WM_COMMAND:
    if (LOWORD(wParam) == IDC_INSTALL_BUTTON) {
      InstallApp(hwnd);
    }
    return 0;

  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
