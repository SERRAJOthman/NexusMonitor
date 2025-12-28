#define _WIN32_WINNT 0x0501
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>


#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define ID_TIMER 1

// ---------------------------------------------------------
// 3D Math & Structures
// ---------------------------------------------------------

typedef struct {
  float x, y, z;
} Point3D;

typedef struct {
  int x, y;
} Point2D;

Point3D cube_vertices[8];
int cube_edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                         {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

#define GRID_SIZE 10
#define GRID_STEP 1
Point3D grid_lines[GRID_SIZE * 4][2];

float rotation_x = 0;
float rotation_y = 0;
float rotation_z = 0;

MEMORYSTATUS memInfo;
double cpu_usage_percent = 0.0;
DWORD const_uptime = 0;

#define HISTORY_SIZE 100
int cpu_history[HISTORY_SIZE] = {0};
int history_idx = 0;

FILETIME prevSysKernel, prevSysUser, prevProcKernel, prevProcUser, prevSysIdle;

// ---------------------------------------------------------
// Matrix Rain
// ---------------------------------------------------------
#define RAIN_COLS 60
#define RAIN_ROWS 40
int rain_drops[RAIN_COLS];

void InitRain() {
  for (int i = 0; i < RAIN_COLS; i++) {
    rain_drops[i] = rand() % RAIN_ROWS - RAIN_ROWS;
  }
}

void UpdateRain() {
  for (int i = 0; i < RAIN_COLS; i++) {
    rain_drops[i]++;
    if (rain_drops[i] > RAIN_ROWS) {
      rain_drops[i] = rand() % RAIN_ROWS - RAIN_ROWS;
    }
  }
}

void DrawRain(HDC hdc, int w, int h) {
  HFONT hFontMatrix =
      CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                 OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                 FIXED_PITCH, "Courier New");
  HFONT oldFont = (HFONT)SelectObject(hdc, hFontMatrix);
  SetBkMode(hdc, TRANSPARENT);

  int col_width = w / RAIN_COLS;
  int row_height = h / RAIN_ROWS;

  for (int x = 0; x < RAIN_COLS; x++) {
    int head = rain_drops[x];
    if (head < 0)
      continue;

    // Draw trail
    for (int y = 0; y < 8; y++) {
      int draw_y = head - y;
      if (draw_y >= 0 && draw_y < RAIN_ROWS) {
        // Fade color
        int brightness = 255 - (y * 30);
        if (brightness < 0)
          brightness = 0;

        SetTextColor(hdc, RGB(0, brightness, 0));

        char ch = (rand() % 2) ? '1' : '0';
        char buf[2] = {ch, '\0'};

        TextOutA(hdc, x * col_width, draw_y * row_height, buf, 1);
      }
    }
  }
  SelectObject(hdc, oldFont);
  DeleteObject(hFontMatrix);
}

// ---------------------------------------------------------
// Initialization
// ---------------------------------------------------------

void InitCube() {
  float size = 1.0f;
  int idx = 0;
  for (int z = -1; z <= 1; z += 2) {
    for (int y = -1; y <= 1; y += 2) {
      for (int x = -1; x <= 1; x += 2) {
        cube_vertices[idx].x = x * size;
        cube_vertices[idx].y = y * size;
        cube_vertices[idx].z = z * size;
        idx++;
      }
    }
  }

  int line_idx = 0;
  float floor_y = 2.0f;
  float half_size = (float)GRID_SIZE / 2.0f;

  for (int i = 0; i <= GRID_SIZE; i++) {
    float pos = -half_size + i * GRID_STEP;
    grid_lines[line_idx][0].x = pos;
    grid_lines[line_idx][0].y = floor_y;
    grid_lines[line_idx][0].z = -half_size;
    grid_lines[line_idx][1].x = pos;
    grid_lines[line_idx][1].y = floor_y;
    grid_lines[line_idx][1].z = half_size;
    line_idx++;
    grid_lines[line_idx][0].x = -half_size;
    grid_lines[line_idx][0].y = floor_y;
    grid_lines[line_idx][0].z = pos;
    grid_lines[line_idx][1].x = half_size;
    grid_lines[line_idx][1].y = floor_y;
    grid_lines[line_idx][1].z = pos;
    line_idx++;
  }

  srand((unsigned int)time(NULL));
}

void InitCPU() { GetSystemTimes(&prevSysIdle, &prevSysKernel, &prevSysUser); }

// ---------------------------------------------------------
// System Data
// ---------------------------------------------------------

ULONGLONG SubtractTimes(FILETIME ftA, FILETIME ftB) {
  ULARGE_INTEGER a, b;
  a.LowPart = ftA.dwLowDateTime;
  a.HighPart = ftA.dwHighDateTime;
  b.LowPart = ftB.dwLowDateTime;
  b.HighPart = ftB.dwHighDateTime;
  return a.QuadPart - b.QuadPart;
}

double GetCPUUsage() {
  FILETIME sysIdle, sysKernel, sysUser;
  GetSystemTimes(&sysIdle, &sysKernel, &sysUser);

  ULONGLONG sysKernelDiff = SubtractTimes(sysKernel, prevSysKernel);
  ULONGLONG sysUserDiff = SubtractTimes(sysUser, prevSysUser);
  ULONGLONG sysIdleDiff = SubtractTimes(sysIdle, prevSysIdle);
  ULONGLONG sysTotal = sysKernelDiff + sysUserDiff;

  prevSysIdle = sysIdle;
  prevSysKernel = sysKernel;
  prevSysUser = sysUser;

  if (sysTotal == 0)
    return 0.0;
  return (double)(sysTotal - sysIdleDiff) / sysTotal * 100.0;
}

void UpdateSystemStats() {
  memInfo.dwLength = sizeof(MEMORYSTATUS);
  GlobalMemoryStatus(&memInfo);
  const_uptime = GetTickCount();
  cpu_usage_percent = GetCPUUsage();
  cpu_history[history_idx] = (int)cpu_usage_percent;
  history_idx = (history_idx + 1) % HISTORY_SIZE;
}

// ---------------------------------------------------------
// Rendering
// ---------------------------------------------------------

Point2D Project(Point3D p, int w, int h) {
  float fov = 400.0f;
  float viewer_distance = 5.0f;

  // Rotate
  float temp_y = p.y * cos(rotation_x) - p.z * sin(rotation_x);
  float temp_z = p.y * sin(rotation_x) + p.z * cos(rotation_x);
  p.y = temp_y;
  p.z = temp_z;

  float temp_x = p.x * cos(rotation_y) + p.z * sin(rotation_y);
  temp_z = -p.x * sin(rotation_y) + p.z * cos(rotation_y);
  p.x = temp_x;
  p.z = temp_z;

  float factor = fov / (viewer_distance + p.z);

  Point2D p2d;
  p2d.x = (int)(p.x * factor) + w / 2; // Center
  p2d.y = (int)(p.y * factor) + h / 2 - 20;
  return p2d;
}

void DrawGraph(HDC hdc, int x, int y, int w, int h) {
  HBRUSH frameBrush = CreateSolidBrush(RGB(10, 20, 30));
  RECT r = {x, y, x + w, y + h};
  FillRect(hdc, &r, frameBrush);
  DeleteObject(frameBrush);

  HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
  SelectObject(hdc, borderPen);
  MoveToEx(hdc, x, y, NULL);
  LineTo(hdc, x, y + h);
  LineTo(hdc, x + w, y + h);

  HPEN graphPen = CreatePen(PS_SOLID, 2, RGB(0, 255, 0));
  SelectObject(hdc, graphPen);

  int step = w / HISTORY_SIZE;
  int startIdx = history_idx;
  int py = y + h - (cpu_history[startIdx] * h / 100);
  MoveToEx(hdc, x, py, NULL);

  for (int i = 0; i < HISTORY_SIZE; i++) {
    int idx = (startIdx + i) % HISTORY_SIZE;
    int val = cpu_history[idx];
    if (val > 100)
      val = 100;
    int ny = y + h - (val * h / 100);
    LineTo(hdc, x + (i * step), ny);
  }

  DeleteObject(borderPen);
  DeleteObject(graphPen);

  SetTextColor(hdc, RGB(0, 255, 0));
  TextOutA(hdc, x + 10, y + 10, "CPU LOAD", 8);
}

void DrawInterface(HDC hdc, int width, int height) {
  HFONT hFontBig =
      CreateFont(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                 OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                 VARIABLE_PITCH, "Arial");
  HFONT hFontMono =
      CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                 OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                 FIXED_PITCH, "Courier New");

  SetBkMode(hdc, TRANSPARENT);

  SelectObject(hdc, hFontBig);
  SetTextColor(hdc, RGB(0, 255, 0)); // Matrix Green
  RECT rectTitle = {20, 20, 600, 60};
  DrawTextA(hdc, "NEXUS // CORE", -1, &rectTitle, DT_LEFT);

  SelectObject(hdc, hFontMono);
  int sidebarY = 80;

  char buffer[128];
  snprintf(buffer, 128, "CPU: %3.1f%%", cpu_usage_percent);
  TextOutA(hdc, 20, sidebarY, buffer, strlen(buffer));
  sidebarY += 25;

  snprintf(buffer, 128, "RAM: %ld%%", memInfo.dwMemoryLoad);
  TextOutA(hdc, 20, sidebarY, buffer, strlen(buffer));
  sidebarY += 25;

  snprintf(buffer, 128, "UP : %lu ms", const_uptime);
  TextOutA(hdc, 20, sidebarY, buffer, strlen(buffer));

  // Stats Graph bottom left
  DrawGraph(hdc, 20, height - 150, 300, 100);

  DeleteObject(hFontBig);
  DeleteObject(hFontMono);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam,
                            LPARAM lParam) {
  static POINT lastMousePos;
  static BOOL isDragging = FALSE;

  switch (uMsg) {
  case WM_CREATE:
    InitCube();
    InitCPU();
    InitRain();
    SetTimer(hwnd, ID_TIMER, 30, NULL);
    UpdateSystemStats();
    return 0;

  case WM_TIMER:
    if (wParam == ID_TIMER) {
      if (!isDragging) {
        rotation_y += 0.02f;
        rotation_z += 0.005f;
      }
      UpdateSystemStats();
      UpdateRain();
      InvalidateRect(hwnd, NULL, FALSE);
    }
    return 0;

  case WM_LBUTTONDOWN:
    isDragging = TRUE;
    lastMousePos.x = LOWORD(lParam);
    lastMousePos.y = HIWORD(lParam);
    SetCapture(hwnd);
    return 0;

  case WM_LBUTTONUP:
    isDragging = FALSE;
    ReleaseCapture();
    return 0;

  case WM_MOUSEMOVE:
    if (isDragging) {
      int x = LOWORD(lParam);
      int y = HIWORD(lParam);
      rotation_y += (x - lastMousePos.x) * 0.01f;
      rotation_x += (y - lastMousePos.y) * 0.01f;
      lastMousePos.x = x;
      lastMousePos.y = y;
    }
    return 0;

  case WM_KEYDOWN:
    if (wParam == VK_ESCAPE)
      PostQuitMessage(0);
    return 0;

  case WM_ERASEBKGND:
    return 1;

  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

    HBRUSH bgBrush = CreateSolidBrush(RGB(5, 5, 5));
    FillRect(memDC, &rc, bgBrush);
    DeleteObject(bgBrush);

    DrawRain(memDC, w, h);

    HPEN cubePen = CreatePen(PS_SOLID, 2, RGB(0, 255, 0));
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(0, 100, 0));
    HBRUSH dotBrush = CreateSolidBrush(RGB(200, 255, 200));

    SelectObject(memDC, gridPen);
    for (int i = 0; i < GRID_SIZE * 4; i++) {
      Point2D p1 = Project(grid_lines[i][0], w, h);
      Point2D p2 = Project(grid_lines[i][1], w, h);
      MoveToEx(memDC, p1.x, p1.y, NULL);
      LineTo(memDC, p2.x, p2.y);
    }

    SelectObject(memDC, cubePen);
    Point2D projected[8];
    for (int i = 0; i < 8; i++)
      projected[i] = Project(cube_vertices[i], w, h);
    for (int i = 0; i < 12; i++) {
      int p1 = cube_edges[i][0];
      int p2 = cube_edges[i][1];
      MoveToEx(memDC, projected[p1].x, projected[p1].y, NULL);
      LineTo(memDC, projected[p2].x, projected[p2].y);
    }

    SelectObject(memDC, dotBrush);
    for (int i = 0; i < 8; i++)
      Ellipse(memDC, projected[i].x - 3, projected[i].y - 3, projected[i].x + 3,
              projected[i].y + 3);

    DeleteObject(cubePen);
    DeleteObject(gridPen);
    DeleteObject(dotBrush);

    DrawInterface(memDC, w, h);

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
    EndPaint(hwnd, &ps);
  }
    return 0;

  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
  const char CLASS_NAME[] = "Nexus4Class";
  WNDCLASS wc = {0};
  wc.lpfnWndProc = WindowProc;
  wc.hInstance = hInstance;
  wc.lpszClassName = CLASS_NAME;
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  RegisterClass(&wc);
  HWND hwnd = CreateWindowEx(0, CLASS_NAME, "Nexus Monitor IV",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU |
                                 WS_MINIMIZEBOX | WS_VISIBLE,
                             CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH,
                             WINDOW_HEIGHT, NULL, NULL, hInstance, NULL);
  if (hwnd == NULL)
    return 0;
  MSG msg = {0};
  while (GetMessage(&msg, NULL, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
  return 0;
}
