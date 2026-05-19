#ifndef CAMERA_H
#define CAMERA_H
#include "vec3.h"
#include "matrix4.h"
typedef struct Camera 
{
	//for view matrix
	Vec3 eye;
	Vec3 target;
	Vec3 up;

	//for perspective projection matrix
	float fov;
	float aspect;
	float nearplane;
	float farplane;

	//matrices
	Matrix4 view_matrix;
	Matrix4 projection_matrix;

	//for spherical based rotation
	float radius;
	float theta; 
	float phi;

	//for safe zoom in/zoom out functionality
	float safe_min_radius;

}Camera;

void camera_init(Camera* outCamera, Vec3* eye, Vec3* target, Vec3* up, float* fov, float* aspect, float* neara, float* fara);
#endif


void camera_spherical_rotation_update(Camera* outCamera);
