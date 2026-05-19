#ifndef MATRIX4_H
#define MATRIX4_H

#include <stddef.h>
#include "vec3.h"

/* =========================
   Matrix4 type
   ========================= */

   /*
       Row-major 4x4 matrix
       Row vectors
       Transform: v' = v * M
   */
typedef struct Matrix4
{
    float m[16];
} Matrix4;

/* =========================
   Construction / Initialization
   ========================= */

void matrix4_identity(Matrix4* out);
void matrix4_zero(Matrix4* out);
void matrix4_copy(Matrix4* out, const Matrix4* src);

/* =========================
   Basic arithmetic
   ========================= */

   /* out = a * b */
void matrix4_mul(Matrix4* out, const Matrix4* a, const Matrix4* b);

/* out = transpose(m) */
void matrix4_transpose(Matrix4* out, const Matrix4* m);

/* =========================
   Vector transforms
   ========================= */

   /* Vec3 treated as position (w = 1) */
void matrix4_mul_vec3_position(Vec3* out, const Matrix4* m, const Vec3* v);

/* Vec3 treated as direction (w = 0) */
void matrix4_mul_vec3_direction(Vec3* out, const Matrix4* m, const Vec3* v);

/* =========================
   Transform matrices
   ========================= */

void matrix4_translation(Matrix4* out, float tx, float ty, float tz);
void matrix4_scale(Matrix4* out, float sx, float sy, float sz);

void matrix4_rotate_x(Matrix4* out, float angle_x);
void matrix4_rotate_y(Matrix4* out, float angle_y);
void matrix4_rotate_z(Matrix4* out, float angle_z);

/* Axis must be normalized */
void matrix4_rotation_axis(Matrix4* out, const Vec3* axis, float radians);

/*
    out = T * R * S
    (correct for row-vector convention)
*/
void matrix4_trs(
    Matrix4* out,
    const Vec3* translation,
    const Vec3* rotation,   /* radians, XYZ order */
    const Vec3* scale
);

/* =========================
   Camera / Projection
   ========================= */

   /*
       Right-handed look-at
       Row-vector convention
   */
void matrix4_look_at(Matrix4* out, const Vec3* eye, const Vec3* target, const Vec3* up);

void matrix4_view(Matrix4* out, const Matrix4* lookat);

/*
    Right-handed perspective projection
*/
//void matrix4_perspective(
//    Matrix4* out,
//    float fov_radians,
//    float aspect,
//    float z_near,
//    float z_far
//);

void matrix4_perspective(Matrix4* out, float fov_y, float aspect, float near, float far);

void matrix4_orthographic(
    Matrix4* out,
    float left,
    float right,
    float bottom,
    float top,
    float z_near,
    float z_far
);

/* =========================
   Advanced operations
   ========================= */

float matrix4_determinant(const Matrix4* m);

int matrix4_inverse(Matrix4* out, const Matrix4* m);



/* Returns 0 if not invertible */
int matrix4_inverse(Matrix4* out, const Matrix4* m);



void matrix4_print(const Matrix4* m);

#endif /* MATRIX4_H */



