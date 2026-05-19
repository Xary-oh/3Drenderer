#include "matrix4.h"
#include <string.h>   /* memcpy */
#include <math.h>
#include <stdio.h>

void matrix4_identity(Matrix4* out)
{
    out->m[0] = 1.0f; out->m[1] = 0.0f; out->m[2] = 0.0f; out->m[3] = 0.0f;
    out->m[4] = 0.0f; out->m[5] = 1.0f; out->m[6] = 0.0f; out->m[7] = 0.0f;
    out->m[8] = 0.0f; out->m[9] = 0.0f; out->m[10] = 1.0f; out->m[11] = 0.0f;
    out->m[12] = 0.0f; out->m[13] = 0.0f; out->m[14] = 0.0f; out->m[15] = 1.0f;
}


void matrix4_zero(Matrix4* out)
{
    memset(out->m, 0, sizeof(float) * 16);
}
    

void matrix4_copy(Matrix4* out, const Matrix4* src)
{
    memcpy(out->m, src->m, sizeof(float) * 16);
}



void matrix4_mul(Matrix4* out, const Matrix4* a, const Matrix4* b)
{
    Matrix4 r;

    for (int row = 0; row < 4; ++row)
    {
        for (int col = 0; col < 4; ++col)
        {
            r.m[row * 4 + col] =
                a->m[row * 4 + 0] * b->m[0 * 4 + col] +
                a->m[row * 4 + 1] * b->m[1 * 4 + col] +
                a->m[row * 4 + 2] * b->m[2 * 4 + col] +
                a->m[row * 4 + 3] * b->m[3 * 4 + col];
        }
    }

    *out = r;
}


void matrix4_transpose(Matrix4* out, const Matrix4* m)
{
    Matrix4 r;

    r.m[0] = m->m[0];
    r.m[1] = m->m[4];
    r.m[2] = m->m[8];
    r.m[3] = m->m[12];

    r.m[4] = m->m[1];
    r.m[5] = m->m[5];
    r.m[6] = m->m[9];
    r.m[7] = m->m[13];

    r.m[8] = m->m[2];
    r.m[9] = m->m[6];
    r.m[10] = m->m[10];
    r.m[11] = m->m[14];

    r.m[12] = m->m[3];
    r.m[13] = m->m[7];
    r.m[14] = m->m[11];
    r.m[15] = m->m[15];

    *out = r;
}



void matrix4_mul_vec3_position(Vec3* out, const Matrix4* m, const Vec3* v)
{
    float x = v->x;
    float y = v->y;
    float z = v->z;
    float w = v->w;
   
    out->x =
        x * m->m[0] +
        y * m->m[4] +
        z * m->m[8] +
        m->m[12];
   

    out->y =
        x * m->m[1] +
        y * m->m[5] +
        z * m->m[9] +
        m->m[13];

    out->z =
        x * m->m[2] +
        y * m->m[6] +
        z * m->m[10] +
        m->m[14];
    out->w =
        x * m->m[3] +
        y * m->m[7] +
        z * m->m[11] +
        m->m[15];
}

void matrix4_mul_vec3_direction(Vec3* out, const Matrix4* m, const Vec3* v)
{
    float x = v->x;
    float y = v->y;
    float z = v->z;

    out->x =
        x * m->m[0] +
        y * m->m[4] +
        z * m->m[8];

    out->y =
        x * m->m[1] +
        y * m->m[5] +
        z * m->m[9];

    out->z =
        x * m->m[2] +
        y * m->m[6] +
        z * m->m[10];
}


void matrix4_translation(Matrix4* out, float tx, float ty, float tz)
{
    // Start with identity
    matrix4_identity(out);

    // Set translation row (last row)
    out->m[12] = tx; // row 3, col 0
    out->m[13] = ty; // row 3, col 1
    out->m[14] = tz; // row 3, col 2
    // out->m[15] = 1.0f; // already identity
}


void matrix4_scale(Matrix4* out, float sx, float sy, float sz)
{
    // Start with zero
    matrix4_zero(out);

    // Diagonal = scaling factors
    out->m[0] = sx; // row 0, col 0
    out->m[5] = sy; // row 1, col 1
    out->m[10] = sz; // row 2, col 2
    out->m[15] = 1.0f; // bottom-right for homogeneous coordinates
}



void matrix4_rotate_x(Matrix4* out, float angle_x)
{
    float angle_rad = (angle_x * 3.14159) / 180.0f;
    float c = cosf(angle_rad);
    float s = sinf(angle_rad);

    matrix4_identity(out);

    out->m[5] = c;   // row 1, col 1
    out->m[6] = -s;   // row 1, col 2
    out->m[9] = s;   // row 2, col 1
    out->m[10] = c;   // row 2, col 2
}

void matrix4_rotate_y(Matrix4* out, float angle_y)
{
    float angle_rad = angle_y * (3.14159f / 180.0f);
    float c = cosf(angle_rad);
    float s = sinf(angle_rad);

    matrix4_identity(out);

    out->m[0] = c;    // row 0, col 0
    out->m[2] = -s;   // row 0, col 2
    out->m[8] = s;    // row 2, col 0
    out->m[10] = c;   // row 2, col 2
}


void matrix4_rotate_z(Matrix4* out, float angle_z)
{
    float angle_rad = (angle_z * 3.14159) / 180.0f;

    float c = cosf(angle_rad);
    float s = sinf(angle_rad);

    matrix4_identity(out);

    out->m[0] = c;   // row 0, col 0
    out->m[1] = s;   // row 0, col 1
    out->m[4] = -s;  // row 1, col 0
    out->m[5] = c;   // row 1, col 1
}


void matrix4_look_at(Matrix4* out, const Vec3* eye, const Vec3* target, const Vec3* up)
{
    Vec3 f, r, u;
    Vec3 temp;
    // Forward = normalize(target - eye)
    temp.x =  eye->x - target->x ;
    temp.y =  eye->y - target->x;
    temp.z =  eye->z - target->x;
    vec3_normalize(&f, &temp);
    // Right = normalize(cross(up, forward))
    vec3_cross(&temp, up ,&f );
    vec3_normalize(&r, &temp);
    // True up = cross(forward, right)
    vec3_cross(&u, &f,&r);
    // Build rotation part (row-major, -Z forward)
    out->m[0] = r.x; out->m[1] = r.y; out->m[2] = r.z;  out->m[3] = 0.0f;
    out->m[4] = u.x; out->m[5] = u.y; out->m[6] = u.z;  out->m[7] = 0.0f;
    out->m[8] = f.x; out->m[9] = f.y; out->m[10] = f.z; out->m[11] = 0.0f;
    out->m[12] = 0.0f; out->m[13] = 0.0f; out->m[14] = 0.0f; out->m[15] = 1.0f;

    // Apply translation: move world opposite to camera position
    float dotx = vec3_dot( &r,eye);
    float doty = vec3_dot( &u, eye);
    float dotz = vec3_dot( &f, eye);
    out->m[3] = -dotx;
    out->m[7] = -doty;
    out->m[11] = -dotz;
}

void matrix4_view(Matrix4* out,const Matrix4 *look_at)
{
    Matrix4 r;
    matrix4_transpose(&r, look_at);
    matrix4_copy(out, &r);
}


void matrix4_perspective(Matrix4* out, float fov_y, float aspect, float near, float far)
{
    float fov_y_radians = fov_y * 3.14159 / 180;
    fov_y = fov_y_radians;
    float f = 1.0f / tanf(fov_y * 0.5f); // cotangent of half FOV
    // Row-major layout for row-vector multiplication
    matrix4_identity(out);

    out->m[0] = f/ aspect;  // row 0, col 0
    out->m[1] = 0.0f;
    out->m[2] = 0.0f;
    out->m[3] = 0.0f;

    out->m[4] = 0.0f;
    out->m[5] = f;           // row 1, col 1
    out->m[6] = 0.0f;
    out->m[7] = 0.0f;

    out->m[8] = 0.0f;
    out->m[9] = 0.0f;
    out->m[10] = (far+ near) / (far - near);   // row 2, col 2
    out->m[11] = -1.0f;                 // row 2, col 3

    out->m[12] = 0.0f;
    out->m[13] = 0.0f;
    out->m[14] = (2.0f*far * near) / (far - near); // row 3, col 2
    out->m[15] = 0.0f;                        // row 3, col 3
}





static float det3(
    float a, float b, float c,
    float d, float e, float f,
    float g, float h, float i)
{
    return
        a * (e * i - f * h) -
        b * (d * i - f * g) +
        c * (d * h - e * g);
}

float matrix4_determinant(const Matrix4* m)
{
    const float* a = m->m;

    float det0 = det3(
        a[5], a[6], a[7],
        a[9], a[10], a[11],
        a[13], a[14], a[15]
    );

    float det1 = det3(
        a[4], a[6], a[7],
        a[8], a[10], a[11],
        a[12], a[14], a[15]
    );

    float det2 = det3(
        a[4], a[5], a[7],
        a[8], a[9], a[11],
        a[12], a[13], a[15]
    );

    float det3_ = det3(
        a[4], a[5], a[6],
        a[8], a[9], a[10],
        a[12], a[13], a[14]
    );

    return
        a[0] * det0 -
        a[1] * det1 +
        a[2] * det2 -
        a[3] * det3_;
}



int matrix4_inverse(Matrix4* out, const Matrix4* m)
{
    float inv[16];
    const float* a = m->m;

    inv[0] = det3(a[5], a[6], a[7], a[9], a[10], a[11], a[13], a[14], a[15]);
    inv[1] = -det3(a[1], a[2], a[3], a[9], a[10], a[11], a[13], a[14], a[15]);
    inv[2] = det3(a[1], a[2], a[3], a[5], a[6], a[7], a[13], a[14], a[15]);
    inv[3] = -det3(a[1], a[2], a[3], a[5], a[6], a[7], a[9], a[10], a[11]);

    inv[4] = -det3(a[4], a[6], a[7], a[8], a[10], a[11], a[12], a[14], a[15]);
    inv[5] = det3(a[0], a[2], a[3], a[8], a[10], a[11], a[12], a[14], a[15]);
    inv[6] = -det3(a[0], a[2], a[3], a[4], a[6], a[7], a[12], a[14], a[15]);
    inv[7] = det3(a[0], a[2], a[3], a[4], a[6], a[7], a[8], a[10], a[11]);

    inv[8] = det3(a[4], a[5], a[7], a[8], a[9], a[11], a[12], a[13], a[15]);
    inv[9] = -det3(a[0], a[1], a[3], a[8], a[9], a[11], a[12], a[13], a[15]);
    inv[10] = det3(a[0], a[1], a[3], a[4], a[5], a[7], a[12], a[13], a[15]);
    inv[11] = -det3(a[0], a[1], a[3], a[4], a[5], a[7], a[8], a[9], a[11]);

    inv[12] = -det3(a[4], a[5], a[6], a[8], a[9], a[10], a[12], a[13], a[14]);
    inv[13] = det3(a[0], a[1], a[2], a[8], a[9], a[10], a[12], a[13], a[14]);
    inv[14] = -det3(a[0], a[1], a[2], a[4], a[5], a[6], a[12], a[13], a[14]);
    inv[15] = det3(a[0], a[1], a[2], a[4], a[5], a[6], a[8], a[9], a[10]);

    float det =
        a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12];

    if (det == 0.0f)
        return 0; // not invertible

    float invDet = 1.0f / det;
    for (int i = 0; i < 16; ++i)
        out->m[i] = inv[i] * invDet;

    return 1;
}

void matrix4_print(const Matrix4* m)
{
    if (!m) return;

    for (int row = 0; row < 4; row++)
    {
        printf("[ ");
        for (int col = 0; col < 4; col++)
        {
            // row-major: element at row,col is m->m[row*4 + col]
            printf("%8.4f ", m->m[row * 4 + col]);
        }
        printf("]\n");
    }
    printf("\n");
}
