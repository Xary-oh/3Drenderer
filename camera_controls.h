#ifndef CAMERA_CONTROLS_H
#define CAMERA_CONTROLS_H

#include "camera.h"

void spherical_handle_mouse_button(Camera* cam, int button, int action, int x, int y);

void spherical_handle_mouse_move(Camera* cam, int x, int y);


void spherical_handle_mouse_wheel(Camera* cam, int delta);





#endif

