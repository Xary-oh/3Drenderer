#ifndef MATH_VEC3_H
#define MATH_VEC3_H

#include <stddef.h>

/* =========================
   Types
   ========================= */

typedef struct Vec3 {
    float x;
    float y;
    float z;
    float w;
} Vec3;

/* =========================
   Construction
   ========================= */

Vec3 vec3(float x, float y, float z);

Vec3 vec3_direction(float x, float y, float z);
/* =========================
   Basic arithmetic
   ========================= */

void vec3_add(Vec3* out, const Vec3* a, const Vec3* b);
void vec3_sub(Vec3* out, const Vec3* a, const Vec3* b);
void vec3_scale(Vec3* out, const Vec3* v, float s);
void vec3_negate(Vec3* out, const Vec3* v);

/* =========================
   Products
   ========================= */

float vec3_dot(const Vec3* a, const Vec3* b);
void  vec3_cross(Vec3* out, const Vec3* a, const Vec3* b);

/* =========================
   Length & distance
   ========================= */

float vec3_length(const Vec3* v);
float vec3_length_sq(const Vec3* v);
float vec3_distance(const Vec3* a, const Vec3* b);
float vec3_distance_sq(const Vec3* a, const Vec3* b);

/* =========================
   Normalization
   ========================= */

   /*
      Normalizes v and writes result to out.
      Returns 1 on success, 0 if length is zero.
   */
void vec3_normalize(Vec3* out, const Vec3* v);

/* =========================
   Advanced operations
   ========================= */

void vec3_lerp(Vec3* out, const Vec3* a, const Vec3* b, float t);
void vec3_project(Vec3* out, const Vec3* v, const Vec3* onto);
void vec3_reflect(Vec3* out, const Vec3* v, const Vec3* normal);

/* =========================
   Comparison
   ========================= */

int vec3_equal(const Vec3* a, const Vec3* b, float epsilon);

/* =========================
   Print
   ========================= */

void vec3_print(const Vec3* v);
#endif /* MATH_VEC3_H */
