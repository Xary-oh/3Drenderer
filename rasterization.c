#include <stdint.h>
static uint32_t sample_texture(float u, float v,
	unsigned char* pixel_data,
	int tex_width, int tex_height,
	int channels) {
	// Flip V coordinate (OBJ uses bottom‑left origin, stb_image uses top‑left)
	v = 1.0f - v;

	// Clamp UV to [0,1]
	if (u < 0.0f) u = 0.0f;
	if (u > 1.0f) u = 1.0f;
	if (v < 0.0f) v = 0.0f;
	if (v > 1.0f) v = 1.0f;

	int x = (int)(u * (tex_width - 1));
	int y = (int)(v * (tex_height - 1));
	int idx = (y * tex_width + x) * channels;

	unsigned char r = pixel_data[idx];
	unsigned char g = pixel_data[idx + 1];
	unsigned char b = pixel_data[idx + 2];

	// Return BGR for Windows DIB
	return (r << 16) | (g << 8) | b;   // RGB order
}

void draw_point(int x, int y, float depth, uint32_t color,uint32_t* framebuffer, float* depth_buffer,int width, int height)
{
	if (x < 0 || x >= width || y < 0 || y >= height)
		return;

	int index = y * width + x;
	if (depth > depth_buffer[index])   // closer pixel wins
	{
		framebuffer[index] = color;
		depth_buffer[index] = depth;
	}
}




void draw_line_horizontal(int x0, int y0, int x1, int y1,float d0, float d1,uint32_t color,uint32_t* framebuffer, float* depth_buffer,int width, int height)
{
	if (x0 > x1)
	{
		// Swap coordinates
		int temp_x = x0, temp_y = y0;
		x0 = x1; y0 = y1;
		x1 = temp_x; y1 = temp_y;
		// Swap depths
		float temp_d = d0;
		d0 = d1;
		d1 = temp_d;
	}

	int dx = x1 - x0;
	int dy = y1 - y0;
	int dir = (dy < 0) ? -1 : 1;
	dy *= dir;

	if (dx != 0)
	{
		int y = y0;
		int p = 2 * dy - dx;
		for (int i = 0; i <= dx; i++)
		{
			// Interpolate depth
			float t = (float)i / dx;
			float depth = d0 + t * (d1 - d0);

			draw_point(x0 + i, y, depth, color,
				framebuffer, depth_buffer, width, height);

			if (p >= 0)
			{
				y += dir;
				p -= 2 * dx;
			}
			p += 2 * dy;
		}
	}
}


void draw_line_vertical(int x0, int y0, int x1, int y1,
	float d0, float d1,
	uint32_t color,
	uint32_t* framebuffer, float* depth_buffer,
	int width, int height)
{
	if (y0 > y1)
	{
		// Swap coordinates
		int temp_x = x0, temp_y = y0;
		x0 = x1; y0 = y1;
		x1 = temp_x; y1 = temp_y;
		// Swap depths
		float temp_d = d0;
		d0 = d1;
		d1 = temp_d;
	}

	int dx = x1 - x0;
	int dy = y1 - y0;
	int dir = (dx < 0) ? -1 : 1;
	dx *= dir;

	if (dy != 0)
	{
		int x = x0;
		int p = 2 * dx - dy;
		for (int i = 0; i <= dy; i++)
		{
			// Interpolate depth
			float t = (float)i / dy;
			float depth = d0 + t * (d1 - d0);

			draw_point(x, y0 + i, depth, color,
				framebuffer, depth_buffer, width, height);

			if (p >= 0)
			{
				x += dir;
				p -= 2 * dy;
			}
			p += 2 * dx;
		}
	}
}



void draw_line(int x0, int y0, float d0,
	int x1, int y1, float d1,
	uint32_t color,
	uint32_t* framebuffer, float* depth_buffer,
	int width, int height)
{
	if (abs(x1 - x0) > abs(y1 - y0))
		draw_line_horizontal(x0, y0, x1, y1, d0, d1, color,
			framebuffer, depth_buffer, width, height);
	else
		draw_line_vertical(x0, y0, x1, y1, d0, d1, color,
			framebuffer, depth_buffer, width, height);
}

// Helper: compute barycentric weights for a point (px,py) inside triangle (x0,y0)-(x1,y1)-(x2,y2)
// Returns false if point is outside.
static int barycentric_weights(int px, int py,
	int x0, int y0, int x1, int y1, int x2, int y2,
	float* w0, float* w1, float* w2) {
	// Compute twice the signed area of the triangle
	float area = (float)((x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0));
	if (fabsf(area) < 1e-6f) return 0;  // degenerate triangle

	// Barycentric coordinates (using edge functions)
	*w0 = ((x1 - x2) * (py - y2) + (y2 - y1) * (px - x2)) / area;
	*w1 = ((x2 - x0) * (py - y0) + (y0 - y2) * (px - x0)) / area;
	*w2 = 1.0f - *w0 - *w1;

	// Check if inside (all coordinates between 0 and 1, with small epsilon)
	if (*w0 < -0.001f || *w1 < -0.001f || *w2 < -0.001f) return 0;
	if (*w0 > 1.001f || *w1 > 1.001f || *w2 > 1.001f) return 0;
	return 1;
}

void draw_triangle_textured(int x0, int y0, float d0, float u0, float v0,
	int x1, int y1, float d1, float u1, float v1,
	int x2, int y2, float d2, float u2, float v2,
	unsigned char* texture_data, int tex_w, int tex_h, int tex_channels,
	uint32_t* framebuffer, float* depth_buffer,
	int fb_width, int fb_height)
{
	// Bounding box
	int min_x = x0; if (x1 < min_x) min_x = x1; if (x2 < min_x) min_x = x2;
	int max_x = x0; if (x1 > max_x) max_x = x1; if (x2 > max_x) max_x = x2;
	int min_y = y0; if (y1 < min_y) min_y = y1; if (y2 < min_y) min_y = y2;
	int max_y = y0; if (y1 > max_y) max_y = y1; if (y2 > max_y) max_y = y2;

	// Clamp to screen
	if (min_x < 0) min_x = 0;
	if (max_x >= fb_width)  max_x = fb_width - 1;
	if (min_y < 0) min_y = 0;
	if (max_y >= fb_height) max_y = fb_height - 1;

	// Compute signed area (2 * area)
	int area2 = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
	if (area2 == 0) return;  // degenerate triangle

	float inv_area = 1.0f / (float)area2;

	for (int py = min_y; py <= max_y; py++) {
		for (int px = min_x; px <= max_x; px++) {
			// Barycentric coordinates using sub‑triangle areas
			float u = ((x2 - x1) * (py - y1) + (y1 - y2) * (px - x1)) * inv_area;
			float v = ((x0 - x2) * (py - y2) + (y2 - y0) * (px - x2)) * inv_area;
			float w = 1.0f - u - v;

			if (u >= -0.001f && v >= -0.001f && w >= -0.001f) {
				// Interpolate depth and UVs
				float depth = u * d0 + v * d1 + w * d2;
				float u_tex = u * u0 + v * u1 + w * u2;
				float v_tex = u * v0 + v * v1 + w * v2;

				uint32_t color = sample_texture(u_tex, v_tex, texture_data, tex_w, tex_h, tex_channels);
				draw_point(px, py, depth, color, framebuffer, depth_buffer, fb_width, fb_height);
			}
		}
	}
}
void draw_triangle_solid(int x0, int y0, float d0,
	int x1, int y1, float d1,
	int x2, int y2, float d2,
	uint32_t color,
	uint32_t* framebuffer, float* depth_buffer,
	int fb_width, int fb_height)
{
	// Bounding box
	int min_x = x0; if (x1 < min_x) min_x = x1; if (x2 < min_x) min_x = x2;
	int max_x = x0; if (x1 > max_x) max_x = x1; if (x2 > max_x) max_x = x2;
	int min_y = y0; if (y1 < min_y) min_y = y1; if (y2 < min_y) min_y = y2;
	int max_y = y0; if (y1 > max_y) max_y = y1; if (y2 > max_y) max_y = y2;

	// Clamp to screen
	if (min_x < 0) min_x = 0;
	if (max_x >= fb_width)  max_x = fb_width - 1;
	if (min_y < 0) min_y = 0;
	if (max_y >= fb_height) max_y = fb_height - 1;

	// Compute signed area (2 * area)
	int area2 = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
	if (area2 == 0) return;  // degenerate triangle

	float inv_area = 1.0f / (float)area2;

	for (int py = min_y; py <= max_y; py++) {
		for (int px = min_x; px <= max_x; px++) {
			// Barycentric coordinates using sub‑triangle areas
			float u = ((x2 - x1) * (py - y1) + (y1 - y2) * (px - x1)) * inv_area;
			float v = ((x0 - x2) * (py - y2) + (y2 - y0) * (px - x2)) * inv_area;
			float w = 1.0f - u - v;

			if (u >= -0.001f && v >= -0.001f && w >= -0.001f) {
				float depth = u * d0 + v * d1 + w * d2;
				draw_point(px, py, depth, color, framebuffer, depth_buffer, fb_width, fb_height);
			}
		}
	}
}