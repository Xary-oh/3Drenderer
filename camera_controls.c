#include "camera.h"


// In camera_controls.c (at the top)
static int g_dragging = 0;
static int g_last_x = 0;
static int g_last_y = 0;
static float g_sensitivity = 0.01f;  // radians per pixel (tweak as needed)




void spherical_handle_mouse_button(Camera* cam, int button, int action, int x, int y)
{
    if (button == 0)   // left button
    {
        if (action == 1) // down
        {
            g_dragging = 1;
            g_last_x = x;
            g_last_y = y;
            // Optional: SetCapture to receive mouse events even outside window
        }
        else // up
        {
            g_dragging = 0;
            // Optional: ReleaseCapture
        }
    }
}

void spherical_handle_mouse_move(Camera* cam, int x, int y)
{
    if (!g_dragging) return;

    int dx = x - g_last_x;
    int dy = y - g_last_y;
    g_last_x = x;
    g_last_y = y;

    // Update spherical angles
    cam->theta += dx * g_sensitivity;   // horizontal rotation
    cam->phi -= dy * g_sensitivity;   // invert so mouse up looks up

    // Clamp phi to avoid flipping
    if (cam->phi < 0.1f) cam->phi = 0.1f;
    if (cam->phi > 3.04f) cam->phi = 3.04f;   // π - 0.1 ≈ 3.04

    // Recalculate eye position and rebuild camera matrices
    camera_spherical_rotation_update(cam);
}


void spherical_handle_mouse_wheel(Camera* cam, int delta)
{
  
    float zoom_speed = 3.0f;

    if (delta > 0)  // Scroll up
        cam->radius -= zoom_speed;
    else  // Scroll down
        cam->radius += zoom_speed;
    
    // Clamp radius to reasonable range
    if (cam->radius < cam->safe_min_radius) cam->radius = cam->safe_min_radius;
    if (cam->radius > 1000000.0f) cam->radius = 1000000.0f;
}

