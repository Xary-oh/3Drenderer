#ifndef	RASTERIZATION_H
#define RASTERIZATION_H

#include <stdint.h>

void draw_point(int x, int y, float depth, uint32_t color,
    uint32_t* framebuffer, float* depth_buffer,
    int width, int height);

void draw_line_horizontal(int x0, int y0, int x1, int y1,
    float d0, float d1,
    uint32_t color,
    uint32_t* framebuffer, float* depth_buffer,
    int width, int height);

void draw_line_vertical(int x0, int y0, int x1, int y1,
    float d0, float d1,
    uint32_t color,
    uint32_t* framebuffer, float* depth_buffer,
    int width, int height);

void draw_line(int x0, int y0, float d0,
    int x1, int y1, float d1,
    uint32_t color,
    uint32_t* framebuffer, float* depth_buffer,
    int width, int height);

void draw_triangle_textured(int x0, int y0, float d0, float u0, float v0,
    int x1, int y1, float d1, float u1, float v1,
    int x2, int y2, float d2, float u2, float v2,
    unsigned char* texture_data, int tex_w, int tex_h, int tex_channels,
    uint32_t* framebuffer, float* depth_buffer,
    int fb_width, int fb_height);

void draw_triangle_solid(int x0, int y0, float d0,
    int x1, int y1, float d1,
    int x2, int y2, float d2,
    uint32_t color,
    uint32_t* framebuffer, float* depth_buffer,
    int fb_width, int fb_height);


#endif