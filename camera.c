#include "camera.h"
#include "vec3.h"
#include "matrix4.h"
#include <math.h>
#include <stdio.h>

void camera_init(Camera* outCamera, Vec3* eye, Vec3* target, Vec3* up, float* fov, float* aspect, float* nearplane, float* farplane) 
{

	outCamera->eye.x = eye->x;
	outCamera->eye.y = eye->y;
	outCamera->eye.z = eye->z;
	outCamera->target.x = target->x;
	outCamera->target.y = target->y;
	outCamera->target.z = target->z;
	outCamera->up.x = up->x;
	outCamera->up.y = up->y;
	outCamera->up.z = up->z;
	outCamera->aspect = *aspect;
	outCamera->fov = *fov;
	outCamera->nearplane = *nearplane;
	outCamera->farplane = *farplane;
	Matrix4 look_at_matrix;
	Matrix4 projection_matrix;
	matrix4_zero(&look_at_matrix);
	matrix4_look_at(&look_at_matrix, eye, target, up);
	matrix4_view(&look_at_matrix, &look_at_matrix);


	matrix4_copy(&(outCamera->view_matrix), &look_at_matrix);
	matrix4_perspective(&(outCamera->projection_matrix), *fov, *aspect, *nearplane, *farplane);

	
	//outCamera->aspect = *aspect;
	//outCamera->fov = *fov;
	//outCamera->nearplane = *nearplane;
	//outCamera->farplane = *farplane;
	float dx = eye->x -target->x;
	float dy =  eye->y - target->y;
	float dz =  eye->z - target->z;
	outCamera->radius = sqrt(dx * dx + dy * dy + dz * dz);
	outCamera->phi = acos(dy / outCamera->radius);
	outCamera->theta = atan2(dx, dz);
	if (outCamera->theta < 0)
		outCamera->theta += 2 * 3.14159;
	
};

void camera_spherical_rotation_update(Camera* outCamera)
{
	outCamera->eye.x = outCamera->target.x + outCamera->radius * sin(outCamera->phi) * sin(outCamera->theta);
	outCamera->eye.y = outCamera->target.y + outCamera->radius * cos(outCamera->phi);
	outCamera->eye.z = outCamera->target.z + outCamera->radius * sin(outCamera->phi) * cos(outCamera->theta);
	//printf("!!! eye x y z: %f\n", outCamera->eye.x, outCamera->eye.y, outCamera->eye.z);
	camera_init(outCamera, &outCamera->eye, &outCamera->target,
		&outCamera->up,&outCamera->fov, &outCamera->aspect, 
		&outCamera->nearplane, &outCamera->farplane);

};

