#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>  
#include <commdlg.h>   // for GetOpenFileName
#include "vec3.h"
#include "matrix4.h"
#include "rasterization.h"
#include "camera.h"
#include "camera_controls.h"
#include "pipeline.h"
#include "objparsing.h"
#include "math.h"
#include "stb_image.h"

static int g_running = 1;

int screen_x[4];
int screen_y[4];
float depths_z[4];

Camera defaultCam;
float camera_distance_from_target;

Mesh* g_model = NULL;   // initially no model loaded
#define ID_FILE_OPEN       1001
#define ID_RES_800x600     1002
#define ID_RES_1280x720    1003
#define ID_RES_1600x900    1004
#define ID_RES_1920x1080   1005
#define ID_COLOR_POPUP     2000   // base ID for color menu items (2000..2006)
#define ID_WIREFRAME_BTN   3001   // dummy, not used for menu, just for hit detection
#define ID_UV_BTN          3002   // dummy for UV button

// Screen coordinate buffers – will be reallocated as needed
int* g_screen_x = NULL;
int* g_screen_y = NULL;
float* g_depths = NULL;
int    g_buffer_capacity = 0;

char g_mtl_path[MAX_PATH] = { 0 };
int width = 1600;          // now changeable
int height = 900;
float fov = 45;
float aspect = 1600.0f / 900.0f;
float neara = 1;
float fara = 1000;

Vec3 my_vertices[4] = {
   {0, 0, 0},  // origin
   {1, 0, 0},  // x-axis
   {0, 1, 0},  // y-axis
   {0, 0, 1}   // z-axis
};

// ==================== EDUCATION MODE GLOBALS ====================
int g_education_mode = 0;
int g_current_slide = 0;
int g_slide_count = 0;
char** g_slide_text = NULL;
RECT g_close_btn = { 0 };
#define PANEL_WIDTH 400
#define PANEL_MARGIN 20
#define BUTTON_WIDTH 80
#define BUTTON_HEIGHT 30

RECT g_prev_btn = { 0 };
RECT g_next_btn = { 0 };
RECT g_exit_btn = { 0 };
RECT g_education_enter_btn = { 0 };
RECT g_color_btn = { 0 };   // background color button

// Wireframe toggle button and flag
RECT g_wireframe_btn = { 0 };
int g_wireframe_mode = 0;   // 0 = solid, 1 = wireframe

// NEW: UV map toggle button and flag
RECT g_uv_btn = { 0 };
int g_uv_mode = 0;          // 0 = off, 1 = show UV wireframe overlay
int g_has_uv = 0;           // becomes 1 if loaded model has texture coordinates

// Double‑buffering globals (will be recreated on resize)
HDC     g_hdcMem = NULL;
HBITMAP g_hbmMem = NULL;
BITMAPINFO g_bitmap_info = { 0 };

// Background color (ARGB)
uint32_t g_bg_color = 0xFF000000;   // black

// Forward declarations
void reset_camera_to_default(void);
void resize_renderer_internal(HWND hwnd, int new_width, int new_height);
void draw_education_panel(HDC hdc);
void draw_education_enter_button(HDC hdc);
void draw_color_button(HDC hdc);
void draw_wireframe_button(HDC hdc);
void draw_uv_button(HDC hdc);          // NEW
void draw_uv_map(uint32_t* fb, float* db);  // NEW

// ==================== RESET CAMERA ====================
void reset_camera_to_default(void)
{
    float default_max_radius = 3.0f;
    Vec3 defaultDirection = vec3(1, 1, 1);
    vec3_normalize(&defaultDirection, &defaultDirection);
    Vec3 defaultEye;
    defaultEye.x = defaultDirection.x * default_max_radius * 4.0f;
    defaultEye.y = defaultDirection.y * default_max_radius * 4.0f;
    defaultEye.z = defaultDirection.z * default_max_radius * 4.0f;
    Vec3 defaultTarget = vec3(0, 0, 0);
    Vec3 defaultUp = vec3(0, 1, 0);
    camera_init(&defaultCam, &defaultEye, &defaultTarget, &defaultUp,
        &defaultCam.fov, &defaultCam.aspect, &defaultCam.nearplane, &defaultCam.farplane);
    defaultCam.safe_min_radius = default_max_radius * 3.0f;
}

// ==================== SLIDE CONTENT ====================
void init_slides(void) {
    static const wchar_t* slides[] = {
        L"Слайд 1: Точка в пространстве (вектор положения)\n\n"
    "In 3D graphics, each point is represented by a vector from the origin:\n"
    "P = (x, y, z).\n\n"
    "The red, green, and blue axes show X, Y, Z.\n"
    "The white point marks the position (1.5, 1.0, 1.2).\n\n"
    "Coordinates are always defined relative to the world origin (0,0,0).",

    "Slide 2: Vectors as direction and displacement\n\n"
    "A vector has length (magnitude) and direction.\n"
    "Unlike a point, it can be freely moved - it represents a change in position.\n\n"
    "Green arrow: from the origin to (2,1,0).\n"
    "Orange arrow: from (1,1,1) to (3,2,1). Both have the same direction and length.",

    "Slide 3: Vector operations: addition and scaling\n\n"
    "Adding two vectors: place the tail of the second at the head of the first.\n"
    "Multiplying by a scalar changes the length.\n\n"
    "Red: u = (2,0,0)\n"
    "Green: v = (0,1.5,0)\n"
    "Yellow: u + v = (2,1.5,0)",

    "Slide 4: What is a matrix?\n\n"
    "A matrix transforms vectors. For example, a 3 by 3 matrix can scale, rotate, or shear.\n"
    "Here we scale X by 2 and Y by 1.5 (the blue cube becomes a stretched magenta box).\n\n"
    "Matrix-vector multiplication: v' = M * v (or v * M, depending on convention, in this renderer we use v * M).",

    "Slide 5: Matrix multiplication (composition)\n\n"
    "Multiplying two matrices applies one transformation after another.\n"
    "Order matters: A*B means apply B first, then A.\n\n"
    "Here we rotate the cube 45 degrees around the Y axis (cyan) - a single matrix built from rotation formulas.",

    "Slide 6: Summary – from points to pixels\n\n"
    "Points are vectors. Matrices move them.\n"
    "The graphics pipeline uses many matrix multiplications:\n"
    "Model (object → world), View (world → camera), Projection (3D → 2D).\n\n"
    "This renderer implements all these steps in software."
    };
    g_slide_count = sizeof(slides) / sizeof(slides[0]);
    g_slide_text = malloc(g_slide_count * sizeof(char*));
    for (int i = 0; i < g_slide_count; i++) {
        g_slide_text[i] = _strdup(slides[i]);
    }
}

void free_slides(void) {
    if (g_slide_text) {
        for (int i = 0; i < g_slide_count; i++) free(g_slide_text[i]);
        free(g_slide_text);
        g_slide_text = NULL;
    }
}

// ==================== BUFFER MANAGEMENT ====================
void ensure_buffer_capacity(int needed)
{
    if (needed <= g_buffer_capacity) return;
    int new_cap = needed + 64;
    g_screen_x = realloc(g_screen_x, new_cap * sizeof(int));
    g_screen_y = realloc(g_screen_y, new_cap * sizeof(int));
    g_depths = realloc(g_depths, new_cap * sizeof(float));
    g_buffer_capacity = new_cap;
}

// ==================== GLOBAL BUFFERS (for dynamic resize) ====================
uint32_t* g_framebuffer = NULL;
float* g_depth_buffer = NULL;

void resize_renderer_internal(HWND hwnd, int new_width, int new_height)
{
    // Free old buffers
    if (g_framebuffer) free(g_framebuffer);
    if (g_depth_buffer) free(g_depth_buffer);
    if (g_hbmMem) DeleteObject(g_hbmMem);
    if (g_hdcMem) DeleteDC(g_hdcMem);

    // Update globals
    width = new_width;
    height = new_height;
    aspect = (float)width / (float)height;

    // Reallocate framebuffer and depth buffer
    g_framebuffer = (uint32_t*)malloc(width * height * sizeof(uint32_t));
    g_depth_buffer = (float*)malloc(width * height * sizeof(float));

    // Update BITMAPINFO
    memset(&g_bitmap_info, 0, sizeof(g_bitmap_info));
    g_bitmap_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_bitmap_info.bmiHeader.biWidth = width;
    g_bitmap_info.bmiHeader.biHeight = -height; // top-down
    g_bitmap_info.bmiHeader.biPlanes = 1;
    g_bitmap_info.bmiHeader.biBitCount = 32;
    g_bitmap_info.bmiHeader.biCompression = BI_RGB;

    // Recreate memory DC and compatible bitmap
    HDC hdcWin = GetDC(hwnd);
    g_hdcMem = CreateCompatibleDC(hdcWin);
    g_hbmMem = CreateCompatibleBitmap(hdcWin, width, height);
    SelectObject(g_hdcMem, g_hbmMem);
    ReleaseDC(hwnd, hdcWin);

    // Update camera projection
    camera_init(&defaultCam, &defaultCam.eye, &defaultCam.target, &defaultCam.up,
        &defaultCam.fov, &aspect, &defaultCam.nearplane, &defaultCam.farplane);
}

// ==================== FILE OPEN DIALOG ====================
void OnFileOpen(HWND hwnd)
{
    if (g_education_mode) {
        MessageBoxA(hwnd, "Cannot load OBJ files while in Education Mode.\nExit Education Mode first.", "Info", MB_OK | MB_ICONINFORMATION);
        return;
    }
    char filename[MAX_PATH] = { 0 };
    OPENFILENAMEA ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = "OBJ Files\0*.obj\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileNameA(&ofn))
    {
        Mesh* new_model = mesh_create_from_obj(filename);
        if (new_model)
        {
            float max_radius = 0.0f;
            for (int i = 0; i < new_model->vertex_count; i++)
            {
                Vec3 pos = new_model->vertices[i].pos;
                float d = sqrtf(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z);
                if (d > max_radius) max_radius = d;
            }
            defaultCam.safe_min_radius = max_radius * 3.0f;
            Vec3 direction = { 1.0f, 1.0f, 1.0f };
            vec3_normalize(&direction, &direction);
            Vec3 eye;
            eye.x = direction.x * max_radius * 4.0f;
            eye.y = direction.y * max_radius * 4.0f;
            eye.z = direction.z * max_radius * 4.0f;
            camera_init(&defaultCam, &eye, &defaultCam.target, &defaultCam.up,
                &defaultCam.fov, &defaultCam.aspect, &defaultCam.nearplane, &defaultCam.farplane);

            if (new_model->mtl_filename[0] != '\0')
            {
                char drive[_MAX_DRIVE], dir[_MAX_DIR], fname[_MAX_FNAME], ext[_MAX_EXT];
                char mtl_full_path[MAX_PATH];
                _splitpath(filename, drive, dir, fname, ext);
                _makepath(mtl_full_path, drive, dir, new_model->mtl_filename, "");
                strcpy(g_mtl_path, mtl_full_path);
            }

            if (g_model) mesh_free(g_model);
            g_model = new_model;
            printf("New model loaded. Bounding radius: %f\n", max_radius);
            g_wireframe_mode = 0;
            g_uv_mode = 0;

            // NEW: check if model has any UV coordinates
            g_has_uv = 0;
            for (int i = 0; i < g_model->vertex_count && !g_has_uv; i++) {
                if (g_model->vertices[i].uv.u != 0.0f || g_model->vertices[i].uv.v != 0.0f) {
                    g_has_uv = 1;
                }
            }
        }
        else
        {
            MessageBoxA(hwnd, "Failed to load OBJ file.", "Error", MB_OK | MB_ICONERROR);
        }
    }
}

// ==================== DRAW UI BUTTONS (GDI) ====================
void draw_color_button(HDC hdc)
{
    int btnW = 100, btnH = 28;
    int btnX = 10, btnY = 10;   // top‑left corner (below menu bar)
    g_color_btn = (RECT){ btnX, btnY, btnX + btnW, btnY + btnH };
    HBRUSH brush = CreateSolidBrush(RGB(80, 80, 80));
    FillRect(hdc, &g_color_btn, brush);
    DeleteObject(brush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextA(hdc, "BG Color", -1, &g_color_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void draw_wireframe_button(HDC hdc)
{
    if (!g_model) return;  // only show when a model exists

    int btnW = 100, btnH = 28;
    int btnX = 120, btnY = 10;   // to the right of BG Color button
    g_wireframe_btn = (RECT){ btnX, btnY, btnX + btnW, btnY + btnH };
    HBRUSH brush = CreateSolidBrush(g_wireframe_mode ? RGB(0, 200, 0) : RGB(200, 100, 0));
    FillRect(hdc, &g_wireframe_btn, brush);
    DeleteObject(brush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextA(hdc, g_wireframe_mode ? "Wireframe ON" : "Wireframe OFF", -1,
        &g_wireframe_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// NEW: Draw UV map toggle button (only if model has texture coordinates)
void draw_uv_button(HDC hdc)
{
    if (!g_model || !g_has_uv) return;

    int btnW = 100, btnH = 28;
    int btnX = 230, btnY = 10;   // next to wireframe button
    g_uv_btn = (RECT){ btnX, btnY, btnX + btnW, btnY + btnH };
    HBRUSH brush = CreateSolidBrush(g_uv_mode ? RGB(0, 200, 0) : RGB(200, 100, 0));
    FillRect(hdc, &g_uv_btn, brush);
    DeleteObject(brush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextA(hdc, g_uv_mode ? "UV Map ON" : "UV Map OFF", -1,
        &g_uv_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// NEW: Draw UV wireframe overlay (2D) into framebuffer
void draw_uv_map(uint32_t* fb, float* db)
{
    if (!g_model || !g_has_uv || !g_uv_mode) return;

    // Define a rectangle in the bottom‑left corner (size 300x300)
    int rectX = 10;
    int rectY = height - 310;   // 10px from bottom, 310px tall (including margin)
    int rectW = 300;
    int rectH = 300;

    // Clear the rectangle area in the depth buffer to ensure lines are visible
    // (We'll set depth to a very close value, so they always appear on top)
    float uv_depth = 0.99f;   // NDC z close to 1 (near camera)

    // For each triangle, draw its three edges in UV space
    for (int i = 0; i < g_model->index_count; i += 3) {
        int i0 = g_model->indices[i];
        int i1 = g_model->indices[i + 1];
        int i2 = g_model->indices[i + 2];

        // Get UV coordinates (u, v) – assuming they are in [0,1] range
        float u0 = g_model->vertices[i0].uv.u;
        float v0 = g_model->vertices[i0].uv.v;
        float u1 = g_model->vertices[i1].uv.u;
        float v1 = g_model->vertices[i1].uv.v;
        float u2 = g_model->vertices[i2].uv.u;
        float v2 = g_model->vertices[i2].uv.v;

        // Map UV to pixel coordinates inside the rectangle
        int x0 = rectX + (int)(u0 * rectW);
        int y0 = rectY + (int)((1.0f - v0) * rectH);   // flip V (screen Y increases downward)
        int x1 = rectX + (int)(u1 * rectW);
        int y1 = rectY + (int)((1.0f - v1) * rectH);
        int x2 = rectX + (int)(u2 * rectW);
        int y2 = rectY + (int)((1.0f - v2) * rectH);

        // Clamp to rectangle bounds (optional)
        // Draw edges using the same line function, with bright green color and constant depth
        draw_line(x0, y0, uv_depth, x1, y1, uv_depth, 0xFF00FF00, fb, db, width, height);
        draw_line(x1, y1, uv_depth, x2, y2, uv_depth, 0xFF00FF00, fb, db, width, height);
        draw_line(x2, y2, uv_depth, x0, y0, uv_depth, 0xFF00FF00, fb, db, width, height);
    }
}

void draw_education_enter_button(HDC hdc)
{
    int btnW = 120, btnH = 30;
    int btnX = width - btnW - 10;
    int btnY = 10;
    g_education_enter_btn = (RECT){ btnX, btnY, btnX + btnW, btnY + btnH };
    HBRUSH brush = CreateSolidBrush(RGB(0, 120, 215));
    FillRect(hdc, &g_education_enter_btn, brush);
    DeleteObject(brush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextA(hdc, "Education Mode", -1, &g_education_enter_btn,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void draw_education_panel(HDC hdc)
{
    // Choose panel width based on resolution
    int panel_width = (width == 800 && height == 600) ? 300 : 400;

    // Panel background
    RECT panelRect = { width - panel_width, 0, width, height };
    HBRUSH panelBrush = CreateSolidBrush(RGB(40, 40, 70));
    FillRect(hdc, &panelRect, panelBrush);
    DeleteObject(panelBrush);

    // Draw slide text
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    RECT textRect = { width - panel_width + PANEL_MARGIN, PANEL_MARGIN,
                      width - PANEL_MARGIN, height - 100 };
    DrawTextA(hdc, g_slide_text[g_current_slide], -1, &textRect,
        DT_WORDBREAK | DT_LEFT);

    // Draw close button (X) at top-right of the panel
    int closeSize = 30;
    int rightMargin = 20;
    g_close_btn = (RECT){ width - closeSize - rightMargin, rightMargin,
                          width - rightMargin, rightMargin + closeSize };
    HBRUSH closeBrush = CreateSolidBrush(RGB(200, 60, 60));
    FillRect(hdc, &g_close_btn, closeBrush);
    DeleteObject(closeBrush);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextA(hdc, "X", -1, &g_close_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Previous, Next, Exit buttons
    int btnY = height - 100;
    int btnX = width - panel_width + 20;
    g_prev_btn = (RECT){ btnX, btnY, btnX + BUTTON_WIDTH, btnY + BUTTON_HEIGHT };
    FillRect(hdc, &g_prev_btn, (HBRUSH)GetStockObject(LTGRAY_BRUSH));
    DrawTextA(hdc, "Prev", -1, &g_prev_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    g_next_btn = (RECT){ btnX + BUTTON_WIDTH + 10, btnY,
                         btnX + 2 * BUTTON_WIDTH + 10, btnY + BUTTON_HEIGHT };
    FillRect(hdc, &g_next_btn, (HBRUSH)GetStockObject(LTGRAY_BRUSH));
    DrawTextA(hdc, "Next", -1, &g_next_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    g_exit_btn = (RECT){ width - panel_width + PANEL_MARGIN, btnY + BUTTON_HEIGHT + 10,
                         width - PANEL_MARGIN, btnY + 2 * BUTTON_HEIGHT + 10 };
    FillRect(hdc, &g_exit_btn, (HBRUSH)GetStockObject(LTGRAY_BRUSH));
    DrawTextA(hdc, "Exit", -1, &g_exit_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ==================== WINDOW PROCEDURE ====================
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_CLOSE || msg == WM_DESTROY)
    {
        g_running = 0;
        PostQuitMessage(0);
        return 0;
    }

    if (msg == WM_MOUSEWHEEL)
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        spherical_handle_mouse_wheel(&defaultCam, delta);
        camera_spherical_rotation_update(&defaultCam);
        return 0;
    }

    if (msg == WM_LBUTTONDOWN)
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        POINT pt = { x, y };

        // Color button works in both education and normal modes
        if (PtInRect(&g_color_btn, pt)) {
            HMENU hColorMenu = CreatePopupMenu();
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 0, L"Black");
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 1, L"Dark Grey");
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 2, L"Light Grey");
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 3, L"White");
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 4, L"Navy");
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 5, L"Dark Green");
            AppendMenu(hColorMenu, MF_STRING, ID_COLOR_POPUP + 6, L"Maroon");
            POINT ptScreen = pt;
            ClientToScreen(hwnd, &ptScreen);
            TrackPopupMenu(hColorMenu, TPM_LEFTALIGN | TPM_TOPALIGN, ptScreen.x, ptScreen.y, 0, hwnd, NULL);
            DestroyMenu(hColorMenu);
            return 0;
        }

        // Wireframe button (only if model loaded)
        if (g_model && PtInRect(&g_wireframe_btn, pt)) {
            g_wireframe_mode = !g_wireframe_mode;
            return 0;
        }

        // NEW: UV map button (only if model has UVs)
        if (g_model && g_has_uv && PtInRect(&g_uv_btn, pt)) {
            g_uv_mode = !g_uv_mode;
            return 0;
        }

        if (g_education_mode)
        {
            if (PtInRect(&g_prev_btn, pt)) { if (g_current_slide > 0) g_current_slide--; return 0; }
            if (PtInRect(&g_next_btn, pt)) { if (g_current_slide < g_slide_count - 1) g_current_slide++; return 0; }
            if (PtInRect(&g_exit_btn, pt)) { g_education_mode = 0; return 0; }
            if (PtInRect(&g_close_btn, pt)) { g_education_mode = 0; return 0; }
        }
        else
        {
            if (PtInRect(&g_education_enter_btn, pt)) {
                if (g_model) { mesh_free(g_model); g_model = NULL; }
                reset_camera_to_default();
                g_education_mode = 1;
                g_current_slide = 0;
                return 0;
            }
        }
        spherical_handle_mouse_button(&defaultCam, 0, 1, x, y);
        SetCapture(hwnd);
        return 0;
    }

    if (msg == WM_LBUTTONUP)
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        spherical_handle_mouse_button(&defaultCam, 0, 0, x, y);
        ReleaseCapture();
        return 0;
    }

    if (msg == WM_MOUSEMOVE)
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        spherical_handle_mouse_move(&defaultCam, x, y);
        return 0;
    }

    if (msg == WM_COMMAND)
    {
        int wmId = LOWORD(wParam);
        if (wmId == ID_FILE_OPEN)
        {
            OnFileOpen(hwnd);
            return 0;
        }
        // Resolution changes
        int new_w = 0, new_h = 0;
        switch (wmId) {
        case ID_RES_800x600:  new_w = 800;  new_h = 600;  break;
        case ID_RES_1280x720: new_w = 1280; new_h = 720; break;
        case ID_RES_1600x900: new_w = 1600; new_h = 900; break;
        case ID_RES_1920x1080:new_w = 1920; new_h = 1080; break;
        default: break;
        }
        if (new_w != 0)
        {
            SetWindowPos(hwnd, NULL, 0, 0, new_w, new_h,
                SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        // Background color popup menu selection
        if (wmId >= ID_COLOR_POPUP && wmId < ID_COLOR_POPUP + 7)
        {
            int idx = wmId - ID_COLOR_POPUP;
            switch (idx) {
            case 0: g_bg_color = 0xFF000000; break; // Black
            case 1: g_bg_color = 0xFF404040; break; // Dark Grey
            case 2: g_bg_color = 0xFFA0A0A0; break; // Light Grey
            case 3: g_bg_color = 0xFFFFFFFF; break; // White
            case 4: g_bg_color = 0xFF000080; break; // Navy
            case 5: g_bg_color = 0xFF006400; break; // Dark Green
            case 6: g_bg_color = 0xFF800000; break; // Maroon
            default: g_bg_color = 0xFF000000; break;
            }
            return 0;
        }
        return 0;
    }

    if (msg == WM_SIZE)
    {
        int new_width = LOWORD(lParam);
        int new_height = HIWORD(lParam);
        if (new_width > 0 && new_height > 0)
        {
            resize_renderer_internal(hwnd, new_width, new_height);
        }
        return 0;
    }

    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ==================== MAIN ====================
int main()
{
    init_slides();

    float max_radius = 3.0f;
    Vec3 defaultDirection = vec3(1, 1, 1);
    vec3_normalize(&defaultDirection, &defaultDirection);
    Vec3 defaulteye;
    defaulteye.x = defaultDirection.x * max_radius * 4.0f;
    defaulteye.y = defaultDirection.y * max_radius * 4.0f;
    defaulteye.z = defaultDirection.z * max_radius * 4.0f;
    defaultCam.safe_min_radius = max_radius * 3.0f;

    Vec3 eye = vec3(defaulteye.x, defaulteye.y, defaulteye.z);
    Vec3 target = vec3(0, 0, 0);
    Vec3 up = vec3(0, 1, 0);
    camera_init(&defaultCam, &eye, &target, &up, &fov, &aspect, &neara, &fara);

    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"SoftwareRendererClass";
    wc.hbrBackground = NULL;
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"Software Renderer - Education Mode",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height,
        NULL, NULL, hInstance, NULL);
    if (!hwnd) return -1;

    // Create menu with File and Resolution submenus
    HMENU hMenuBar = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    AppendMenu(hFileMenu, MF_STRING, ID_FILE_OPEN, L"&Open...\tCtrl+O");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    HMENU hResMenu = CreatePopupMenu();
    AppendMenu(hResMenu, MF_STRING, ID_RES_800x600, L"800 x 600");
    AppendMenu(hResMenu, MF_STRING, ID_RES_1280x720, L"1280 x 720");
    AppendMenu(hResMenu, MF_STRING, ID_RES_1600x900, L"1600 x 900");
    AppendMenu(hResMenu, MF_STRING, ID_RES_1920x1080, L"1920 x 1080");
    AppendMenu(hFileMenu, MF_POPUP, (UINT_PTR)hResMenu, L"&Resolution");
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, L"&File");
    SetMenu(hwnd, hMenuBar);

    // Initial allocation of framebuffer and depth buffer
    g_framebuffer = (uint32_t*)malloc(width * height * sizeof(uint32_t));
    g_depth_buffer = (float*)malloc(width * height * sizeof(float));

    memset(&g_bitmap_info, 0, sizeof(g_bitmap_info));
    g_bitmap_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_bitmap_info.bmiHeader.biWidth = width;
    g_bitmap_info.bmiHeader.biHeight = -height;
    g_bitmap_info.bmiHeader.biPlanes = 1;
    g_bitmap_info.bmiHeader.biBitCount = 32;
    g_bitmap_info.bmiHeader.biCompression = BI_RGB;

    HDC hdcWin = GetDC(hwnd);
    g_hdcMem = CreateCompatibleDC(hdcWin);
    g_hbmMem = CreateCompatibleBitmap(hdcWin, width, height);
    SelectObject(g_hdcMem, g_hbmMem);
    ReleaseDC(hwnd, hdcWin);

    // Main loop
    while (g_running)
    {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        // Clear buffers
        for (int i = 0; i < width * height; i++) g_depth_buffer[i] = -1e30f;
        for (int i = 0; i < width * height; i++) g_framebuffer[i] = g_bg_color;

        // Transform and draw axes
        pipeline_transform_vertices(&defaultCam, my_vertices, 4, screen_x, screen_y, depths_z, width, height);
        draw_line(screen_x[0], screen_y[0], depths_z[0], screen_x[1], screen_y[1], depths_z[1],
            0xFFFF0000, g_framebuffer, g_depth_buffer, width, height); // X axis red
        draw_line(screen_x[0], screen_y[0], depths_z[0], screen_x[2], screen_y[2], depths_z[2],
            0xFF00FF00, g_framebuffer, g_depth_buffer, width, height); // Y axis green
        draw_line(screen_x[0], screen_y[0], depths_z[0], screen_x[3], screen_y[3], depths_z[3],
            0xFF0000FF, g_framebuffer, g_depth_buffer, width, height); // Z axis blue

        // Draw loaded model if any
        if (g_model) {
            ensure_buffer_capacity(g_model->vertex_count);
            Vec3* positions = malloc(g_model->vertex_count * sizeof(Vec3));
            for (int i = 0; i < g_model->vertex_count; i++) positions[i] = g_model->vertices[i].pos;
            pipeline_transform_vertices(&defaultCam, positions, g_model->vertex_count,
                g_screen_x, g_screen_y, g_depths, width, height);
            free(positions);

            if (g_wireframe_mode) {
                // Wireframe rendering: draw only edges of each triangle in green
                for (int i = 0; i < g_model->index_count; i += 3) {
                    int i0 = g_model->indices[i];
                    int i1 = g_model->indices[i + 1];
                    int i2 = g_model->indices[i + 2];
                    int x0 = g_screen_x[i0], y0 = g_screen_y[i0];
                    int x1 = g_screen_x[i1], y1 = g_screen_y[i1];
                    int x2 = g_screen_x[i2], y2 = g_screen_y[i2];
                    float d0 = g_depths[i0], d1 = g_depths[i1], d2 = g_depths[i2];
                    draw_line(x0, y0, d0, x1, y1, d1, 0xFF00FF00, g_framebuffer, g_depth_buffer, width, height);
                    draw_line(x1, y1, d1, x2, y2, d2, 0xFF00FF00, g_framebuffer, g_depth_buffer, width, height);
                    draw_line(x2, y2, d2, x0, y0, d0, 0xFF00FF00, g_framebuffer, g_depth_buffer, width, height);
                }
            }
            else {
                // Solid rendering (textured or fallback)
                for (int i = 0; i < g_model->index_count; i += 3) {
                    int i0 = g_model->indices[i];
                    int i1 = g_model->indices[i + 1];
                    int i2 = g_model->indices[i + 2];
                    int x0 = g_screen_x[i0], y0 = g_screen_y[i0];
                    int x1 = g_screen_x[i1], y1 = g_screen_y[i1];
                    int x2 = g_screen_x[i2], y2 = g_screen_y[i2];
                    float d0 = g_depths[i0], d1 = g_depths[i1], d2 = g_depths[i2];
                    float u0 = g_model->vertices[i0].uv.u, v0 = g_model->vertices[i0].uv.v;
                    float u1 = g_model->vertices[i1].uv.u, v1 = g_model->vertices[i1].uv.v;
                    float u2 = g_model->vertices[i2].uv.u, v2 = g_model->vertices[i2].uv.v;
                    int mat_idx = g_model->triangle_materials[i / 3];
                    if (mat_idx >= 0 && g_model->materials[mat_idx].texture_data) {
                        draw_triangle_textured(x0, y0, d0, u0, v0,
                            x1, y1, d1, u1, v1,
                            x2, y2, d2, u2, v2,
                            g_model->materials[mat_idx].texture_data,
                            g_model->materials[mat_idx].tex_width,
                            g_model->materials[mat_idx].tex_height,
                            g_model->materials[mat_idx].tex_channels,
                            g_framebuffer, g_depth_buffer, width, height);
                    }
                    else {
                        draw_triangle_solid(x0, y0, d0, x1, y1, d1, x2, y2, d2,
                            0x00CCCCCC, g_framebuffer, g_depth_buffer, width, height);
                    }
                }
            }
        }

        // Education mode extra visuals
        if (g_education_mode) {
            switch (g_current_slide) {
            case 0:  // Point at (1.5, 1.0, 1.2)
            {
                Vec3 point = { 1.5f, 1.0f, 1.2f };
                int sx, sy; float sz;
                pipeline_transform_vertices(&defaultCam, &point, 1, &sx, &sy, &sz, width, height);
                draw_point(sx, sy, sz, 0xFFFFFFFF, g_framebuffer, g_depth_buffer, width, height);
                break;
            }
            case 1:  // Two arrows: from origin to (2,1,0) and from (1,1,1) to (3,2,1)
            {
                Vec3 start1 = { 0,0,0 }, end1 = { 2,1,0 };
                Vec3 start2 = { 1,1,1 }, end2 = { 3,2,1 };
                int s1x, s1y; float s1z; int e1x, e1y; float e1z;
                int s2x, s2y; float s2z; int e2x, e2y; float e2z;
                pipeline_transform_vertices(&defaultCam, &start1, 1, &s1x, &s1y, &s1z, width, height);
                pipeline_transform_vertices(&defaultCam, &end1, 1, &e1x, &e1y, &e1z, width, height);
                pipeline_transform_vertices(&defaultCam, &start2, 1, &s2x, &s2y, &s2z, width, height);
                pipeline_transform_vertices(&defaultCam, &end2, 1, &e2x, &e2y, &e2z, width, height);
                // Draw lines (green and orange)
                draw_line(s1x, s1y, s1z, e1x, e1y, e1z, 0xFF00FF00, g_framebuffer, g_depth_buffer, width, height);
                draw_line(s2x, s2y, s2z, e2x, e2y, e2z, 0xFFFFA500, g_framebuffer, g_depth_buffer, width, height);
                break;
            }
            case 2:  // Vector addition: u=(2,0,0), v=(0,1.5,0), sum=(2,1.5,0)
            {
                Vec3 u = { 2,0,0 }, v = { 0,1.5f,0 }, sum = { 2,1.5f,0 };
                int ux, uy; float uz; int vx, vy; float vz; int sx, sy; float sz;
                pipeline_transform_vertices(&defaultCam, &u, 1, &ux, &uy, &uz, width, height);
                pipeline_transform_vertices(&defaultCam, &v, 1, &vx, &vy, &vz, width, height);
                pipeline_transform_vertices(&defaultCam, &sum, 1, &sx, &sy, &sz, width, height);
                // Draw from origin
                int ox, oy; float oz;
                Vec3 origin = { 0,0,0 };
                pipeline_transform_vertices(&defaultCam, &origin, 1, &ox, &oy, &oz, width, height);
                draw_line(ox, oy, oz, ux, uy, uz, 0xFFFF0000, g_framebuffer, g_depth_buffer, width, height);
                draw_line(ox, oy, oz, vx, vy, vz, 0xFF00FF00, g_framebuffer, g_depth_buffer, width, height);
                draw_line(ox, oy, oz, sx, sy, sz, 0xFFFFFF00, g_framebuffer, g_depth_buffer, width, height);
                break;
            }
            case 3:  // Scaled cube (scale X by 2, Y by 1.5) – show original (blue) and scaled (magenta)
            {
                // Original unit cube vertices (range -1..1)
                Vec3 original_verts[8] = {
                    {-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1},
                    {-1,1,-1},{1,1,-1},{1,1,1},{-1,1,1}
                };
                // Scaled cube: x*2, y*1.5, z unchanged
                Vec3 scaled_verts[8];
                for (int i = 0; i < 8; i++) {
                    scaled_verts[i] = original_verts[i];
                    scaled_verts[i].x *= 2.0f;
                    scaled_verts[i].y *= 1.5f;
                }

                int cube_edges[12][2] = {
                    {0,1},{1,2},{2,3},{3,0},
                    {4,5},{5,6},{6,7},{7,4},
                    {0,4},{1,5},{2,6},{3,7}
                };

                // Draw original cube (blue)
                int tx[8], ty[8]; float tz[8];
                pipeline_transform_vertices(&defaultCam, original_verts, 8, tx, ty, tz, width, height);
                for (int e = 0; e < 12; e++) {
                    draw_line(tx[cube_edges[e][0]], ty[cube_edges[e][0]], tz[cube_edges[e][0]],
                        tx[cube_edges[e][1]], ty[cube_edges[e][1]], tz[cube_edges[e][1]],
                        0xFF0000FF, g_framebuffer, g_depth_buffer, width, height); // blue
                }

                // Draw scaled cube (magenta)
                pipeline_transform_vertices(&defaultCam, scaled_verts, 8, tx, ty, tz, width, height);
                for (int e = 0; e < 12; e++) {
                    draw_line(tx[cube_edges[e][0]], ty[cube_edges[e][0]], tz[cube_edges[e][0]],
                        tx[cube_edges[e][1]], ty[cube_edges[e][1]], tz[cube_edges[e][1]],
                        0xFFFF00FF, g_framebuffer, g_depth_buffer, width, height); // magenta
                }
                break;
            }
            case 4:  // Rotated cube (45° around Y)
            {
                Vec3 cube_verts[8] = {
                    {-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1},
                    {-1,1,-1},{1,1,-1},{1,1,1},{-1,1,1}
                };
                float angle = 45.0f * 3.14159265f / 180.0f;
                float c = cosf(angle), s = sinf(angle);
                // Rotation around Y: x' = x*c + z*s, z' = -x*s + z*c
                for (int i = 0; i < 8; i++) {
                    float x = cube_verts[i].x;
                    float z = cube_verts[i].z;
                    cube_verts[i].x = x * c + z * s;
                    cube_verts[i].z = -x * s + z * c;
                }
                int cube_edges[12][2] = {
                    {0,1},{1,2},{2,3},{3,0},
                    {4,5},{5,6},{6,7},{7,4},
                    {0,4},{1,5},{2,6},{3,7}
                };
                int tx[8], ty[8]; float tz[8];
                pipeline_transform_vertices(&defaultCam, cube_verts, 8, tx, ty, tz, width, height);
                for (int e = 0; e < 12; e++) {
                    draw_line(tx[cube_edges[e][0]], ty[cube_edges[e][0]], tz[cube_edges[e][0]],
                        tx[cube_edges[e][1]], ty[cube_edges[e][1]], tz[cube_edges[e][1]],
                        0xFF00FFFF, g_framebuffer, g_depth_buffer, width, height); // cyan
                }
                break;
            }
            // case 5: no extra visuals (summary slide)
            default: break;
            }
        }

        // NEW: Draw UV map overlay (if enabled) – after 3D scene, before UI buttons
        draw_uv_map(g_framebuffer, g_depth_buffer);

        // Draw everything to off‑screen memory DC
        StretchDIBits(g_hdcMem, 0, 0, width, height, 0, 0, width, height,
            g_framebuffer, &g_bitmap_info, DIB_RGB_COLORS, SRCCOPY);

        // Draw UI overlays
        if (g_education_mode) {
            draw_education_panel(g_hdcMem);
        }
        else {
            draw_education_enter_button(g_hdcMem);
        }
        // Draw color, wireframe and UV buttons
        draw_color_button(g_hdcMem);
        draw_wireframe_button(g_hdcMem);
        draw_uv_button(g_hdcMem);   // NEW

        // Blit to window
        HDC hdcWin2 = GetDC(hwnd);
        BitBlt(hdcWin2, 0, 0, width, height, g_hdcMem, 0, 0, SRCCOPY);
        ReleaseDC(hwnd, hdcWin2);
    }

    // Cleanup
    DeleteDC(g_hdcMem);
    DeleteObject(g_hbmMem);
    if (g_framebuffer) free(g_framebuffer);
    if (g_depth_buffer) free(g_depth_buffer);
    mesh_free(g_model);
    free(g_screen_x); free(g_screen_y); free(g_depths);
    free_slides();
    return 0;
}