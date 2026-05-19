#ifndef PIPELINE_H

#define PIPELINE_H
	

#include "camera.h"
#include "vec3.h"



void viewport_transform(int* screen_x, int* screen_y, float* depth_z, const Vec3* v, const float width, const float height);

void perspective_divide(const Vec3* v);


void pipeline_transform_vertices(Camera* camera, Vec3* world_vertices, int num_vertices, int* screen_x, int* screen_y, float* depths, int screen_width, int screen_height);
#endif
