#include "vec3.h"
#include <math.h>
#include <stdio.h>

/* =========================
   Construction
   ========================= */

Vec3 vec3(float x, float y, float z)
{
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
    return v;
}

Vec3 vec3_direction(float x, float y, float z) {
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
}

/* =========================
   Basic arithmetic
   ========================= */

void vec3_add(Vec3* out, const Vec3* a, const Vec3* b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

void vec3_sub(Vec3* out, const Vec3* a, const Vec3* b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

void vec3_scale(Vec3* out, const Vec3* v, float s)
{
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

void vec3_negate(Vec3* out, const Vec3* v)
{
    out->x = -v->x;
    out->y = -v->y;
    out->z = -v->z;
}

/* =========================
   Products
   ========================= */

float vec3_dot(const Vec3* a, const Vec3* b)
{
    return a->x * b->x +
        a->y * b->y +
        a->z * b->z;
}

void vec3_cross(Vec3* out, const Vec3* a, const Vec3* b)
{
    /*
       Use temporaries to allow out == a or out == b safely
    */
    float x = a->y * b->z - a->z * b->y;
    float y = -(a->x * b->z - a->z * b->x);
    float z = a->x * b->y - a->y * b->x;

    out->x = x;
    out->y = y;
    out->z = z;
}

/* =========================
   Length & distance
   ========================= */

float vec3_length_sq(const Vec3* v)
{
    return vec3_dot(v, v);
}

float vec3_length(const Vec3* v)
{
    return sqrtf(vec3_length_sq(v));
}

float vec3_distance_sq(const Vec3* a, const Vec3* b)
{
    float dx = b->x - a->x;
    float dy = b->y - a->y;
    float dz = b->z - a->z;

    return dx * dx + dy * dy + dz * dz;
}

float vec3_distance(const Vec3* a, const Vec3* b)
{
    return sqrtf(vec3_distance_sq(a, b));
}

/* =========================
   Normalization
   ========================= */

void vec3_normalize(Vec3* out, const Vec3* v)
{
    float len_sq = vec3_length_sq(v);

    if (len_sq <= 0.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return;
    }

    float inv_len = 1.0f / sqrtf(len_sq);

    out->x = v->x * inv_len;
    out->y = v->y * inv_len;
    out->z = v->z * inv_len;

    
}

/* =========================
   Advanced operations
   ========================= */

void vec3_lerp(Vec3* out, const Vec3* a, const Vec3* b, float t)
{
    out->x = a->x + (b->x - a->x) * t;
    out->y = a->y + (b->y - a->y) * t;
    out->z = a->z + (b->z - a->z) * t;
}

void vec3_project(Vec3* out, const Vec3* v, const Vec3* onto)
{
    float denom = vec3_dot(onto, onto);

    if (denom <= 0.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return;
    }

    float scale = vec3_dot(v, onto) / denom;

    out->x = onto->x * scale;
    out->y = onto->y * scale;
    out->z = onto->z * scale;
}

void vec3_reflect(Vec3* out, const Vec3* v, const Vec3* normal)
{
    /* assumes normal is normalized */
    float d = vec3_dot(v, normal);

    out->x = v->x - 2.0f * d * normal->x;
    out->y = v->y - 2.0f * d * normal->y;
    out->z = v->z - 2.0f * d * normal->z;
}

/* =========================
   Comparison
   ========================= */

int vec3_equal(const Vec3* a, const Vec3* b, float epsilon)
{
    return (fabsf(a->x - b->x) <= epsilon) &&
        (fabsf(a->y - b->y) <= epsilon) &&
        (fabsf(a->z - b->z) <= epsilon);
}

void vec3_print(const Vec3* a)
{
    printf("Vector: x=%f, y=%f, z=%f, w=%f\n", a->x, a->y, a->z, a->w);
};


