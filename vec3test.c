#include "vec3.h"
#include "vec3test.h"
#include <stdio.h>


/* =========================
   Basic arithmetic
   ========================= */
void vec3_add_test(Vec3* out, const Vec3* a,const Vec3* b)
{
	vec3_add(out, a, b);
	printf("sum = %f %f %f\n", out->x, out->y, out->z);

}

void vec3_sub_test(Vec3* out, const Vec3* a, const Vec3* b) 
{
	vec3_sub(out, a, b);
	printf("sub = %f %f %f\n", out->x, out->y, out->z);

};

void vec3_scale_test(Vec3* out, const Vec3* v, float s) 
{
	vec3_scale(out, v, s);
	printf("scale = %f %f %f\n", out->x, out->y, out->z);

};


void vec3_negate_test(Vec3* out, const Vec3* v) 
{
	vec3_negate(out, v);
	printf("Negated Vector = %f %f %f\n", out->x, out->y, out->z);

};
/* =========================
   Products
   ========================= */
float vec3_dot_test(const Vec3* a, const Vec3* b) 
{
	float product = vec3_dot(a, b);
	printf("dot product: %f\n", product);
	return product;
};

void vec3_cross_test(Vec3* out, const Vec3* a, const Vec3* b)
{
	vec3_cross(out, a, b);
	printf("cross product: %f %f %f\n", out->x, out->y, out->z);
};


/* =========================
   Length & distance
   ========================= */

float vec3_length_sq_test(const Vec3* v)
{
	float vecLengthSq = vec3_length_sq(v);
	printf("vector length squared: %f\n", vecLengthSq);
	return vecLengthSq;
};

float vec3_length_test(const Vec3* v) 
{
	float vecLength = vec3_length(v);
	printf("vector length: %f\n", vecLength);
	return vecLength;
};

float vec3_distance_sq_test(const Vec3* a, const Vec3* b)
{
	float vecDistanceSquared = vec3_distance_sq(a, b);
	printf("distance between vectors squared: %f\n", vecDistanceSquared);
	return vecDistanceSquared;
}

float vec3_distance_test(const Vec3* a, const Vec3* b)
{
	float vecDistance = vec3_distance(a, b);
	printf("distance between vectors: %f\n", vecDistance);
	return vecDistance;
}

/* =========================
   Normalization
   ========================= */

   /*
	  Normalizes v and writes result to out.
	  Returns 1 on success, 0 if length is zero.
   */

void vec3_normalize_test(Vec3* out, const Vec3* v) 
{
	vec3_normalize(out, v);
	printf("Normalized vector: %f %f %f\n", out->x, out->y, out->z);
};

/* =========================
   Advanced operations
   ========================= */

void vec3_lerp_test(Vec3* out, const Vec3* a, const Vec3* b, float t)
{
	vec3_lerp(out, a, b, t);
	printf("Linearly interpolated vector: %f %f %f\n", out->x, out->y, out->z);
}


void vec3_project_test(Vec3* out, const Vec3* v, const Vec3* onto) 
{
	vec3_project(out, v, onto);
	printf("projected vector: %f %f %f\n", out->x, out->y, out->z);
};

void vec3_reflect_test(Vec3* out, const Vec3* v, const Vec3* normal) 
{
	vec3_reflect(out, v, normal);
	printf("reflected vector: %f %f %f\n", out->x, out->y, out->z);
};


/* =========================
   Comparison
   ========================= */

int vec3_equal_test(const Vec3* a, const Vec3* b, float epsilon) 
{
	int boolean = vec3_equal(a, b, epsilon);
	if (boolean) 
	{
		printf("true\n");
	}
	else 
	{
		printf("false\n");
	}

	return 1;
};


/* =========================
   Print functions
   ========================= */






