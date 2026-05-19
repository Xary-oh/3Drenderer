#ifndef MATH_VEC3TEST_H
#define MATH_VEC3TEST_H
#include "vec3.h"



/* =========================
   Basic arithmetic
   ========================= */
void vec3_add_test(Vec3* out, Vec3* a, Vec3* b);
void vec3_sub_test(Vec3* out, const Vec3* a, const Vec3* b);
void vec3_scale_test(Vec3* out, const Vec3* v, float s);
void vec3_negate_test(Vec3* out, const Vec3* v);


/* =========================
   Products
   ========================= */

float vec3_dot_test(const Vec3* a, const Vec3* b);
void  vec3_cross_test(Vec3* out, const Vec3* a, const Vec3* b);

/* =========================
   Length & distance
   ========================= */


float vec3_length_sq_test(const Vec3* v);
float vec3_length_test(const Vec3* v);
float vec3_distance_test(const Vec3* a, const Vec3* b);
float vec3_distance_sq_test(const Vec3* a, const Vec3* b);

/* =========================
   Normalization
   ========================= */

   /*
      Normalizes v and writes result to out.
      Returns 1 on success, 0 if length is zero.
   */
void vec3_normalize_test(Vec3* out, const Vec3* v);


/* =========================
   Advanced operations
   ========================= */

void vec3_lerp_test(Vec3* out, const Vec3* a, const Vec3* b, float t);

void vec3_project_test(Vec3* out, const Vec3* v, const Vec3* onto);

void vec3_reflect_test(Vec3* out, const Vec3* v, const Vec3* normal);


/* =========================
   Comparison
   ========================= */


int vec3_equal_test(const Vec3* a, const Vec3* b, float epsilon);


/* =========================
   Print functions
   ========================= */











#endif