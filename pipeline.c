#include "vec3.h"
#include "camera.h"
#include "matrix4.h"
#include "stdio.h"


void viewport_transform(int* screen_x, int* screen_y, float* depth_z, const Vec3* v, const float width, const float height)
{
	*screen_x = (int)((v->x + 1.0f) * 0.5f * width);
	*screen_y = (int)((1.0f - v->y) * 0.5f * height);
	*depth_z = (v->z + 1.0f) * 0.5f;

	// Optional: Add bounds checking
	if (*screen_x < 0) *screen_x = 0;
	if (*screen_x >= width) *screen_x = (int)width - 1;
	if (*screen_y < 0) *screen_y = 0;
	if (*screen_y >= height) *screen_y = (int)height - 1;
};


void perspective_divide(Vec3* v) 
{
	v->x = v->x / v->w;
	v->y = v->y / v->w;
	v->z = v->z / v->w;
};


void pipeline_transform_vertices(Camera* camera, Vec3* world_vertices, int num_vertices,
	int* screen_x, int* screen_y, float* depths, 
	int screen_width, int screen_height) 
{
	for(int i = 0; i< num_vertices;i++)
	{
		Vec3 current_vertex = world_vertices[i];
		Vec3 current_vertex_view;
		matrix4_mul_vec3_position(&current_vertex_view, &camera->view_matrix, &current_vertex);
		Vec3 current_vertex_proj;
		matrix4_mul_vec3_position(&current_vertex_proj, &camera->projection_matrix, &current_vertex_view);
		perspective_divide(&current_vertex_proj);
		int result_x;
		int result_y;
		float result_z_depth;
		viewport_transform(&result_x, &result_y, &result_z_depth, &current_vertex_proj, screen_width, screen_height);
		screen_x[i] = result_x;
		screen_y[i] = result_y;
		depths[i] = result_z_depth;
	}
};

